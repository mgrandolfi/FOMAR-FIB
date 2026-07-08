// =============================================================================
//  FOMAR -- Lab 4
//  Automatic computation of the Jacobian and resolution of the
//  inverse kinematic problem by the pseudo-inversion technique.
//
//  Author: Mateus Grandolfi Albuquerque
//
//  Build:   g++ -O2 -std=c++17 -o jacobian_ik jacobian_ik.cpp
//  Usage:   ./jacobian_ik <mode>
//             mode = 0  -> only diagnostics (T_W, J, A, B, M, first delta-theta)
//             mode = 3  -> point 3: linear trajectory, render with POV-Ray
//             mode = 4a -> point 4a: same as 3 but freezing joint #5
//             mode = 4b -> point 4b: non-constant speed trajectory, d = 7
//
//  The program reads the file ./taula-DH  (4 columns: alpha, a, d, theta;
//  alpha and theta are stored in DEGREES) and updates it after each frame.
//  The POV-Ray scene file jcb.pov reads taula-DH at every render.
// =============================================================================

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <algorithm>

using std::cout;
using std::endl;
using std::string;
using std::vector;

// ---------------------------------------------------------------------------
//  Constants
// ---------------------------------------------------------------------------
static constexpr int    N_JOINTS = 9;          // internal d.o.f.
static constexpr int    M_EXT    = 3;          // external d.o.f. (x, y, nx)
static constexpr int    N_STEPS  = 90;         // animation frames
static constexpr double L_LINK   = 2.0;        // length of every link
static constexpr double L_CLAMP  = 1.56;       // length of the clamp (end-effector)
static constexpr double DEG2RAD  = M_PI / 180.0;
static constexpr double RAD2DEG  = 180.0 / M_PI;

// ---------------------------------------------------------------------------
//  Small 4x4-matrix utilities
// ---------------------------------------------------------------------------
using Mat4 = double[4][4];

static void mat4_identity(Mat4 A)
{
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            A[i][j] = (i == j) ? 1.0 : 0.0;
}

static void mat4_copy(const Mat4 A, Mat4 B)
{
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            B[i][j] = A[i][j];
}

static void mat4_mul(const Mat4 A, const Mat4 B, Mat4 C)
{
    Mat4 R;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            double s = 0.0;
            for (int k = 0; k < 4; ++k) s += A[i][k] * B[k][j];
            R[i][j] = s;
        }
    mat4_copy(R, C);
}

// Modified-DH link transformation, REVOLUTION joint:
//     T(alpha, a, d, theta) = Rx(alpha) * Tx(a) * Tz(d) * Rz(theta)
// Equivalent closed form (jacobian_calculation.pdf):
//                 |  ctheta       -stheta        0     a       |
//     T  =        |  calpha*sth    calpha*cth   -salpha -d*salpha|
//                 |  salpha*sth    salpha*cth    calpha  d*calpha|
//                 |  0             0             0       1       |
static void build_T(double alpha_deg, double a_link, double d_off,
                    double theta_deg, Mat4 T)
{
    double ca = cos(alpha_deg * DEG2RAD), sa = sin(alpha_deg * DEG2RAD);
    double ct = cos(theta_deg * DEG2RAD), st = sin(theta_deg * DEG2RAD);

    T[0][0] = ct;        T[0][1] = -st;        T[0][2] = 0.0;   T[0][3] = a_link;
    T[1][0] = ca * st;   T[1][1] = ca * ct;    T[1][2] = -sa;   T[1][3] = -d_off * sa;
    T[2][0] = sa * st;   T[2][1] = sa * ct;    T[2][2] = ca;    T[2][3] =  d_off * ca;
    T[3][0] = 0.0;       T[3][1] = 0.0;        T[3][2] = 0.0;   T[3][3] = 1.0;
}

// Derivative of T with respect to theta (revolution joint).
// jacobian_calculation.pdf:
//                 | -stheta       -ctheta       0     0 |
//     D  =        |  calpha*cth   -calpha*sth   0     0 |
//                 |  salpha*cth   -salpha*sth   0     0 |
//                 |  0             0            0     0 |
static void build_D(double alpha_deg, double /*a_link*/, double /*d_off*/,
                    double theta_deg, Mat4 D)
{
    double ca = cos(alpha_deg * DEG2RAD), sa = sin(alpha_deg * DEG2RAD);
    double ct = cos(theta_deg * DEG2RAD), st = sin(theta_deg * DEG2RAD);

    D[0][0] = -st;       D[0][1] = -ct;        D[0][2] = 0.0;   D[0][3] = 0.0;
    D[1][0] = ca * ct;   D[1][1] = -ca * st;   D[1][2] = 0.0;   D[1][3] = 0.0;
    D[2][0] = sa * ct;   D[2][1] = -sa * st;   D[2][2] = 0.0;   D[2][3] = 0.0;
    D[3][0] = 0.0;       D[3][1] = 0.0;        D[3][2] = 0.0;   D[3][3] = 0.0;
}

// ---------------------------------------------------------------------------
//  DH table I/O
// ---------------------------------------------------------------------------
//  File format (one row per joint):
//        alpha , a , d , theta ,
//  alpha and theta in degrees, a and d are lengths (units consistent with
//  the rest of the scene).
//
//  The kinematic chain used in this exercise has N = 9 mobile joints,
//  followed by a rigid transform of length L_CLAMP = 1.56 that takes
//  the {9}-frame to the clamp (this last transform has alpha = a' = 1.56,
//  d = 0, theta = 0 and contributes nothing to the Jacobian since theta
//  is not a degree of freedom).
struct DHRow { double alpha, a, d, theta; };

static vector<DHRow> read_DH(const string& path)
{
    std::ifstream f(path);
    if (!f) { std::cerr << "Cannot open " << path << '\n'; std::exit(1); }

    vector<DHRow> rows;
    string raw, line;
    while (std::getline(f, raw)) raw += '\n', line += raw;
    // Replace commas with spaces so that the file
    // 0.0, 0.0, 0.0, 82.401,
    // can be tokenised easily.
    for (auto& c : line) if (c == ',') c = ' ';

    std::stringstream ss(line);
    DHRow r;
    while (ss >> r.alpha >> r.a >> r.d >> r.theta) rows.push_back(r);
    return rows;
}

static void write_DH(const string& path, const vector<DHRow>& rows)
{
    std::ofstream f(path);
    if (!f) { std::cerr << "Cannot write " << path << '\n'; std::exit(1); }
    f << std::fixed << std::setprecision(6);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        f << "   " << std::setw(8) << rows[i].alpha << ", "
          <<        std::setw(8) << rows[i].a     << ", "
          <<        std::setw(8) << rows[i].d     << ", "
          <<        std::setw(11)<< rows[i].theta;
        if (i + 1 < rows.size()) f << ",";
        f << '\n';
    }
}

// ---------------------------------------------------------------------------
//  3x3 matrix utilities (only what we need: determinant + cofactor inverse)
// ---------------------------------------------------------------------------
//  Inversion of a 3x3 matrix using the classical adjugate formula
//  (the pseudo-code provided in the lab material).
static double inv3x3(const double A[3][3], double B[3][3])
{
    double det = A[0][0]*A[1][1]*A[2][2]
               + A[0][1]*A[1][2]*A[2][0]
               + A[0][2]*A[1][0]*A[2][1]
               - A[0][2]*A[1][1]*A[2][0]
               - A[0][0]*A[1][2]*A[2][1]
               - A[0][1]*A[1][0]*A[2][2];

    B[0][0] = A[1][1]*A[2][2] - A[1][2]*A[2][1];
    B[0][1] = A[1][2]*A[2][0] - A[1][0]*A[2][2];
    B[0][2] = A[1][0]*A[2][1] - A[1][1]*A[2][0];

    B[1][0] = A[2][1]*A[0][2] - A[2][2]*A[0][1];
    B[1][1] = A[2][2]*A[0][0] - A[2][0]*A[0][2];
    B[1][2] = A[2][0]*A[0][1] - A[2][1]*A[0][0];

    B[2][0] = A[0][1]*A[1][2] - A[0][2]*A[1][1];
    B[2][1] = A[0][2]*A[1][0] - A[0][0]*A[1][2];
    B[2][2] = A[0][0]*A[1][1] - A[0][1]*A[1][0];

    // Note: the adjugate formula gives B = adj(A)/det.  The off-diagonal
    // pairs B(i,j) and B(j,i) computed above are the (i,j) cofactor and
    // (j,i) cofactor, i.e.  B = transpose(cofactor).
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) B[i][j] /= det;
    return det;
}

// ---------------------------------------------------------------------------
//  Forward kinematics and Jacobian
// ---------------------------------------------------------------------------
//
//  Conventions of this exercise (see jcb.pov):
//
//    -  N = 9 mobile joints, all of REVOLUTION type, all with alpha = 0
//       (in fact the whole movement is planar in z = 0).
//    -  The clamp tip is reached through an extra, rigid transformation
//       of pure translation L_CLAMP = 1.56 along the x-axis of frame {9}.
//    -  The three external variables we control are the three numbers
//       boxed in the homogeneous matrix  0_T_clamp :
//          X1 =  ^0T_clamp[0][3]   ( = x_clamp )
//          X2 =  ^0T_clamp[1][3]   ( = y_clamp )
//          X3 =  ^0T_clamp[0][0]   ( = cos(phi) = (n_clamp)_x  )
//
//  The clamp transform T_C = build_T(0, 1.56, 0, 0).
//  The total chain is:    T_W = T_1 * T_2 * ... * T_N * T_C
//
//  Jacobian column j (j = 1..N):
//    DX_j = T_1 * T_2 * ... * T_{j-1} * D_j * T_{j+1} * ... * T_N * T_C
//    J(0, j-1) = DX_j[0][3]
//    J(1, j-1) = DX_j[1][3]
//    J(2, j-1) = DX_j[0][0]
//
//  build_links() fills the link transformations T[1..N] (one per row of
//  the DH table) and the constant clamp transformation T_C.

struct Kinematics {
    Mat4 T[N_JOINTS + 1];   // T[1..N]
    Mat4 D[N_JOINTS + 1];   // D[1..N]
    Mat4 T_C;               // clamp rigid transform
    Mat4 T_W;               // 0_T_clamp
};

static void build_links(const vector<DHRow>& rows, Kinematics& K)
{
    for (int j = 1; j <= N_JOINTS; ++j) {
        const DHRow& r = rows[j - 1];
        build_T(r.alpha, r.a, r.d, r.theta, K.T[j]);
        build_D(r.alpha, r.a, r.d, r.theta, K.D[j]);
    }
    build_T(0.0, L_CLAMP, 0.0, 0.0, K.T_C);
}

static void forward_kinematics(Kinematics& K)
{
    Mat4 acc; mat4_identity(acc);
    for (int j = 1; j <= N_JOINTS; ++j) mat4_mul(acc, K.T[j], acc);
    mat4_mul(acc, K.T_C, K.T_W);
}

// Build the 3 x 9 Jacobian J using the algorithm of jacobian_calculation.pdf.
// Returns also the current external coordinates X = (x, y, nx).
static void build_jacobian(const Kinematics& K, double J[3][N_JOINTS], double X[3])
{
    X[0] = K.T_W[0][3];
    X[1] = K.T_W[1][3];
    X[2] = K.T_W[0][0];

    for (int j = 1; j <= N_JOINTS; ++j) {
        Mat4 acc; mat4_identity(acc);
        for (int k = 1; k <= N_JOINTS; ++k) {
            if (k == j) mat4_mul(acc, K.D[k], acc);
            else        mat4_mul(acc, K.T[k], acc);
        }
        Mat4 DX; mat4_mul(acc, K.T_C, DX);
        J[0][j - 1] = DX[0][3];
        J[1][j - 1] = DX[1][3];
        J[2][j - 1] = DX[0][0];
    }
}

// ---------------------------------------------------------------------------
//  Pseudo-inversion utilities
// ---------------------------------------------------------------------------
// A = J . J^T   (3 x 3)
static void compute_A(const double J[3][N_JOINTS], double A[3][3])
{
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            double s = 0.0;
            for (int k = 0; k < N_JOINTS; ++k) s += J[i][k] * J[j][k];
            A[i][j] = s;
        }
}

// Pseudo-inverse M = J^T . B   (9 x 3)
static void compute_pseudoinverse(const double J[3][N_JOINTS],
                                  const double B[3][3],
                                  double M[N_JOINTS][3])
{
    for (int i = 0; i < N_JOINTS; ++i)
        for (int j = 0; j < 3; ++j) {
            double s = 0.0;
            for (int k = 0; k < 3; ++k) s += J[k][i] * B[k][j];
            M[i][j] = s;
        }
}

// delta_theta = M . delta_X   (9-vector)  (in radians)
static void apply_pseudoinverse(const double M[N_JOINTS][3],
                                const double dX[3],
                                double dTheta_rad[N_JOINTS])
{
    for (int i = 0; i < N_JOINTS; ++i) {
        double s = 0.0;
        for (int j = 0; j < 3; ++j) s += M[i][j] * dX[j];
        dTheta_rad[i] = s;
    }
}

// ---------------------------------------------------------------------------
//  Pretty-printers used in the diagnostics
// ---------------------------------------------------------------------------
static void print_mat4(const char* tag, const Mat4 A)
{
    cout << "\n  " << tag << ":\n";
    cout << std::fixed << std::setprecision(5);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) cout << std::setw(10) << A[i][j];
        cout << '\n';
    }
}

static void print_J(const char* tag, const double J[3][N_JOINTS])
{
    cout << "\n  " << tag << ":\n";
    cout << std::fixed << std::setprecision(6);
    static const char* lab[3] = {
        "d X / d fi:        ",
        "d Y / d fi:        ",
        "d r_up_left / d fi:"
    };
    for (int i = 0; i < 3; ++i) {
        cout << "    " << lab[i] << "   ";
        for (int j = 0; j < N_JOINTS; ++j) cout << std::setw(11) << J[i][j];
        cout << '\n';
    }
}

static void print_3x3(const char* tag, const double A[3][3])
{
    cout << "\n  " << tag << ":\n";
    cout << std::fixed << std::setprecision(5);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) cout << std::setw(13) << A[i][j];
        cout << '\n';
    }
}

static void print_M(const char* tag, const double M[N_JOINTS][3])
{
    cout << "\n  " << tag << ":\n";
    cout << std::fixed << std::setprecision(5);
    for (int i = 0; i < N_JOINTS; ++i) {
        for (int j = 0; j < 3; ++j) cout << std::setw(13) << M[i][j];
        cout << '\n';
    }
}

// ---------------------------------------------------------------------------
//  Main driver
// ---------------------------------------------------------------------------
//
//  Trajectory selection: the function returns the target value of the
//  three external variables (X1, X2, X3) at frame i (0 <= i <= N_STEPS).
//
//  - Mode 3, 4a : linear interpolation from x = 13 to x = 4, y = -0.5, nx = 0.5.
//  - Mode 4b    : non-constant speed,  x_final = d (here d = 7), formula
//                 x(i) = 13 + (8 i^2 - 21 i Nf + d i Nf) / Nf^2.

static constexpr double X_INIT_X = 13.0;
static constexpr double X_INIT_Y = -0.5;
static constexpr double X_INIT_N = 0.5;   //  = sin(30 deg)

static void target_X(int mode, int i, int Nf, double X[3], int d_digit = 7)
{
    X[1] = X_INIT_Y;
    X[2] = X_INIT_N;
    if (mode == 4 /*4b*/) {
        double Nf2 = double(Nf) * Nf;
        X[0] = 13.0 +
               (8.0 * i * i  -  21.0 * i * Nf  +  d_digit * i * Nf) / Nf2;
    } else {
        double xfin = 4.0;
        X[0] = 13.0 + (xfin - 13.0) * double(i) / Nf;
    }
}

// Render the frame number 'frame' calling pov-ray on the local jcb.pov.
// The taula-DH file in the current directory is assumed to have already
// been updated with the joint angles corresponding to this frame.
static void render_frame(int frame)
{
    char cmd[1024];
    std::snprintf(cmd, sizeof(cmd),
                  "povray +Ijcb.pov +Oframe_%03d.png "
                  "+W640 +H480 +Q9 +A0.3 -D +FN > /dev/null 2>&1",
                  frame);
    int rc = std::system(cmd);
    if (rc != 0) {
        std::cerr << "  *** pov-ray failed for frame " << frame
                  << " (rc=" << rc << ")\n";
    }
}

int main(int argc, char* argv[])
{
    string mode_s = (argc > 1) ? argv[1] : "0";

    // -----------------------------------------------------------------------
    // 1) Read the DH table and perform forward-kinematics diagnostics.
    // -----------------------------------------------------------------------
    vector<DHRow> rows = read_DH("taula-DH");
    if (int(rows.size()) != N_JOINTS) {
        std::cerr << "Expected " << N_JOINTS << " rows in taula-DH, got "
                  << rows.size() << '\n';
        return 1;
    }

    Kinematics K;
    build_links(rows, K);
    forward_kinematics(K);

    if (mode_s == "0") {
        cout << "================================================================\n";
        cout << "  Diagnostics for the initial configuration (taula-DH)\n";
        cout << "================================================================\n";
        print_mat4("Tw = T1 . T2 . ... . T9 . T_clamp", K.T_W);

        double J[3][N_JOINTS], X[3];
        build_jacobian(K, J, X);
        print_J("Jacobian (3 x 9): rows = (dX, dY, d r_up_left)/d fi_j", J);

        double A[3][3], B[3][3];
        compute_A(J, A);
        print_3x3("A = J . J^T", A);
        double det = inv3x3(A, B);
        cout << "\n  det(A) = " << std::fixed << std::setprecision(5) << det << '\n';
        print_3x3("B = A^{-1}", B);

        double M[N_JOINTS][3];
        compute_pseudoinverse(J, B, M);
        print_M("M = J^T . B  (pseudo-inverse, 9 x 3)", M);

        // First step: dX from initial (13,-0.5,0.5) to first target (12.9,-0.5,0.5)
        // when the whole movement is divided in 90 steps (mode 3/4a).
        double X0[3], X1[3], dX[3], dTh[N_JOINTS];
        target_X(3, 0, N_STEPS, X0);
        target_X(3, 1, N_STEPS, X1);
        for (int k = 0; k < 3; ++k) dX[k] = X1[k] - X0[k];
        cout << "\n  dX (first step, mode 3): ("
             << dX[0] << ", " << dX[1] << ", " << dX[2] << ")\n";
        apply_pseudoinverse(M, dX, dTh);
        cout << "\n  d theta (first step, in radians):\n";
        for (int i = 0; i < N_JOINTS; ++i)
            cout << "      " << std::fixed << std::setprecision(6)
                 << dTh[i] << '\n';
        return 0;
    }

    // -----------------------------------------------------------------------
    // 2) Inverse-kinematic loop (modes "3", "4a", "4b").
    // -----------------------------------------------------------------------
    bool freeze_j5 = (mode_s == "4a");
    int  mode_int  = (mode_s == "4b") ? 4 : 3;
    int  d_digit   = 7;     // last digit of NIE Y0481687N (>= 5  =>  4b applies)

    // Save the initial DH for the first render and for reference.
    vector<DHRow> rows0 = rows;
    write_DH("taula-DH", rows);
    render_frame(0);

    double X_prev[3];
    target_X(mode_int, 0, N_STEPS, X_prev, d_digit);

    cout << "  step       x_targ       y_targ      nx_targ      max|dth|\n";
    cout << std::fixed << std::setprecision(6);

    for (int step = 1; step <= N_STEPS; ++step) {

        // Re-build kinematics in the current configuration:
        build_links(rows, K);
        forward_kinematics(K);

        double J[3][N_JOINTS], X_now[3];
        build_jacobian(K, J, X_now);

        // (Point 4a) freeze joint #5  ==>  zero out column 5 of the Jacobian
        if (freeze_j5)
            for (int i = 0; i < 3; ++i) J[i][4] = 0.0;

        double A[3][3], B[3][3];
        compute_A(J, A);
        inv3x3(A, B);

        double M[N_JOINTS][3];
        compute_pseudoinverse(J, B, M);

        // Use the current actual position as the reference, so that any
        // numerical drift away from the target is corrected on the fly.
        double X_targ[3], dX[3];
        target_X(mode_int, step, N_STEPS, X_targ, d_digit);
        for (int k = 0; k < 3; ++k) dX[k] = X_targ[k] - X_now[k];

        double dTh[N_JOINTS];
        apply_pseudoinverse(M, dX, dTh);

        // (Point 4a) make really sure that joint #5 is frozen
        if (freeze_j5) dTh[4] = 0.0;

        // Update joint angles (theta is stored in degrees in the DH file).
        double maxd = 0.0;
        for (int i = 0; i < N_JOINTS; ++i) {
            rows[i].theta += dTh[i] * RAD2DEG;
            maxd = std::max(maxd, std::fabs(dTh[i]));
        }

        cout << "  " << std::setw(4) << step
             << "  " << std::setw(11) << X_targ[0]
             << "  " << std::setw(11) << X_targ[1]
             << "  " << std::setw(11) << X_targ[2]
             << "  " << std::setw(11) << maxd << '\n';

        write_DH("taula-DH", rows);
        render_frame(step);

        for (int k = 0; k < 3; ++k) X_prev[k] = X_targ[k];
    }

    // Restore the initial taula-DH so re-running keeps the same starting
    // point (useful when launching 4a or 4b after 3).
    write_DH("taula-DH", rows0);
    return 0;
}
