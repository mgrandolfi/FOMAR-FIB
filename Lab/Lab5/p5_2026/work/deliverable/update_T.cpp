// =============================================================================
//  FOMAR -- Lab 5 / Collision asteroid-meteorite
//  Updating of the homogeneous transformation matrix T(t) describing the
//  position and orientation of asteroid Toutatis after the collision with
//  a small meteorite.
//
//  Author: Mateus Grandolfi Albuquerque
//
//  Build:   g++ -O2 -std=c++17 -o update_T update_T.cpp
//
//  Usage:
//      ./update_T  [dt]     -> reads transforma.dat, advances one step
//                              and overwrites transforma.dat
//
//      ./update_T --check   -> validates against transforma0/1/2.dat
//                              (dt = 1.0, three iterations)
//
//      ./update_T --init    -> writes the identity transform (t = 0)
//                              into transforma.dat (initialises the loop)
//
//      ./update_T --report dt nsteps  -> writes diagnostic info
//                                        for the dt-vs-dt/2 study
//                                        (does not modify transforma.dat)
//
//  The 12 stored numbers represent the 4 columns of the homogeneous
//  matrix  T = [R | P] :
//      R[0][0] R[1][0] R[2][0]    (column 1)
//      R[0][1] R[1][1] R[2][1]    (column 2)
//      R[0][2] R[1][2] R[2][2]    (column 3)
//      P[0]    P[1]    P[2]       (column 4)
//
//  Physical model (see guide.ps, guide2.ps, asteroid_validation_data.txt):
//
//      Vcm = P_mom / M_tot                (linear-momentum conservation)
//      L_0 = M2 * (rc x vc)               (constant in the BASE frame)
//      L_s = R^T * L_0                    (same vector in the BODY frame)
//      w_s = I^{-1} * L_s                 (body-frame angular velocity)
//
//      Rm = Rx(wx*dt/2) Ry(wy*dt/2) Rz(wz*dt) Ry(wy*dt/2) Rx(wx*dt/2)
//      R'  = R * Rm                       (orientation update, body frame)
//      P'  = P + Vcm * dt                 (CM-position update, base frame)
// =============================================================================

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <string>

// ---------------------------------------------------------------------------
//  Physical parameters  (read directly from before.pov)
// ---------------------------------------------------------------------------
static constexpr double M2  = 0.027;        // meteorite mass
static constexpr double M1  = 1.0;          // Toutatis mass
static constexpr double MT  = M1 + M2;      // total mass

static constexpr double Xc = 0.333;         // collision point (BASE)
static constexpr double Yc = 0.465;
static constexpr double Zc = 1.333;

static constexpr double Vx = -0.450;        // meteorite velocity (BASE)
static constexpr double Vy = -0.015;
static constexpr double Vz = -0.161;

// Inertia matrix of Toutatis (diagonal) -- BODY frame
static constexpr double I11 = 0.686;
static constexpr double I22 = 0.726;
static constexpr double I33 = 0.213;

// ---------------------------------------------------------------------------
//  Mini 3x3 algebra
// ---------------------------------------------------------------------------
using Mat3 = double[3][3];
using Vec3 = double[3];

static void mat3_identity(Mat3 A) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) A[i][j] = (i == j) ? 1.0 : 0.0;
}

static void mat3_copy(const Mat3 A, Mat3 B) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) B[i][j] = A[i][j];
}

static void mat3_mul(const Mat3 A, const Mat3 B, Mat3 C) {
    Mat3 R;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            double s = 0.0;
            for (int k = 0; k < 3; ++k) s += A[i][k] * B[k][j];
            R[i][j] = s;
        }
    mat3_copy(R, C);
}

static void mat3_T_vec(const Mat3 A, const Vec3 v, Vec3 r) {
    for (int i = 0; i < 3; ++i)
        r[i] = A[0][i] * v[0] + A[1][i] * v[1] + A[2][i] * v[2];
}

// Elementary rotation matrices  (right-handed, active rotation)
static void Rx(double a, Mat3 R) {
    double c = std::cos(a), s = std::sin(a);
    R[0][0]=1; R[0][1]=0; R[0][2]=0;
    R[1][0]=0; R[1][1]=c; R[1][2]=-s;
    R[2][0]=0; R[2][1]=s; R[2][2]= c;
}
static void Ry(double a, Mat3 R) {
    double c = std::cos(a), s = std::sin(a);
    R[0][0]= c; R[0][1]=0; R[0][2]=s;
    R[1][0]= 0; R[1][1]=1; R[1][2]=0;
    R[2][0]=-s; R[2][1]=0; R[2][2]=c;
}
static void Rz(double a, Mat3 R) {
    double c = std::cos(a), s = std::sin(a);
    R[0][0]=c; R[0][1]=-s; R[0][2]=0;
    R[1][0]=s; R[1][1]= c; R[1][2]=0;
    R[2][0]=0; R[2][1]= 0; R[2][2]=1;
}

// ---------------------------------------------------------------------------
//  Conserved quantities (computed once, at startup)
// ---------------------------------------------------------------------------
struct Conserved {
    double Vcm[3];     // velocity of CM after impact
    double L0 [3];     // total angular momentum (BASE frame)
    double Pmom[3];    // total linear momentum
};

static Conserved compute_conserved()
{
    Conserved C{};
    // P = m2 * v
    C.Pmom[0] = M2 * Vx;
    C.Pmom[1] = M2 * Vy;
    C.Pmom[2] = M2 * Vz;
    // Vcm = P / M_total
    C.Vcm[0]  = C.Pmom[0] / MT;
    C.Vcm[1]  = C.Pmom[1] / MT;
    C.Vcm[2]  = C.Pmom[2] / MT;
    // L0 = m2 * ( rc  x  v )   (asteroid contribution is zero, at rest)
    C.L0[0] = M2 * (Yc * Vz - Zc * Vy);
    C.L0[1] = M2 * (Zc * Vx - Xc * Vz);
    C.L0[2] = M2 * (Xc * Vy - Yc * Vx);
    return C;
}

// ---------------------------------------------------------------------------
//  Accurate finite-dt body rotation  Rm  (guide2.ps formula).
//      Rm = Rx(wx dt/2) Ry(wy dt/2) Rz(wz dt) Ry(wy dt/2) Rx(wx dt/2)
// ---------------------------------------------------------------------------
static void build_Rm(const Vec3 w, double dt, Mat3 Rm)
{
    Mat3 Rxh, Ryh, Rzz, tmp;
    Rx(w[0] * dt * 0.5, Rxh);
    Ry(w[1] * dt * 0.5, Ryh);
    Rz(w[2] * dt,       Rzz);

    mat3_mul(Rxh, Ryh, tmp);   // tmp = Rxh * Ryh
    mat3_mul(tmp, Rzz, Rm);    // Rm  = tmp * Rzz
    mat3_mul(Rm,  Ryh, tmp);   // tmp = Rm  * Ryh
    mat3_mul(tmp, Rxh, Rm);    // Rm  = tmp * Rxh
}

// ---------------------------------------------------------------------------
//  One integration step:    (R,P) -- dt -->  (R',P')
// ---------------------------------------------------------------------------
static void step(const Mat3 R, const Vec3 P,
                 const Conserved& C, double dt,
                 Mat3 Rnew, Vec3 Pnew,
                 Vec3 w_out = nullptr)
{
    Vec3 Ls, w;
    mat3_T_vec(R, C.L0, Ls);          // Ls = R^T * L0   (body frame)
    w[0] = Ls[0] / I11;
    w[1] = Ls[1] / I22;
    w[2] = Ls[2] / I33;               // w  = I^-1 * Ls

    if (w_out) { w_out[0]=w[0]; w_out[1]=w[1]; w_out[2]=w[2]; }

    Mat3 Rm;
    build_Rm(w, dt, Rm);
    mat3_mul(R, Rm, Rnew);            // R' = R * Rm

    Pnew[0] = P[0] + C.Vcm[0] * dt;
    Pnew[1] = P[1] + C.Vcm[1] * dt;   // P' = P + Vcm * dt
    Pnew[2] = P[2] + C.Vcm[2] * dt;
}

// ---------------------------------------------------------------------------
//  File I/O.  Storage order matches after.pov  ( column-major  R |  P ).
// ---------------------------------------------------------------------------
static bool read_T(const char* fname, Mat3 R, Vec3 P)
{
    FILE* f = std::fopen(fname, "r");
    if (!f) return false;
    double q[12]; int got = 0;
    char tok[64]; int c;
    // Robust tokeniser : ignore commas and whitespace.
    while (got < 12 && (c = std::fgetc(f)) != EOF) {
        if (std::isspace(c) || c == ',') continue;
        int n = 0; tok[n++] = (char)c;
        while ((c = std::fgetc(f)) != EOF) {
            if (std::isspace(c) || c == ',') break;
            if (n < 62) tok[n++] = (char)c;
        }
        tok[n] = '\0';
        q[got++] = std::atof(tok);
        if (c == EOF) break;
    }
    std::fclose(f);
    if (got != 12) return false;
    // Column-major into R, P
    R[0][0]=q[0]; R[1][0]=q[1]; R[2][0]=q[2];
    R[0][1]=q[3]; R[1][1]=q[4]; R[2][1]=q[5];
    R[0][2]=q[6]; R[1][2]=q[7]; R[2][2]=q[8];
    P[0]=q[9];    P[1]=q[10];   P[2]=q[11];
    return true;
}

static bool write_T(const char* fname, const Mat3 R, const Vec3 P)
{
    FILE* f = std::fopen(fname, "w");
    if (!f) return false;
    std::fprintf(f,
        " %10.6f, %10.6f, %10.6f, %10.6f, %10.6f, %10.6f,"
        " %10.6f, %10.6f, %10.6f, %10.6f, %10.6f, %10.6f\n",
        R[0][0], R[1][0], R[2][0],
        R[0][1], R[1][1], R[2][1],
        R[0][2], R[1][2], R[2][2],
        P[0],    P[1],    P[2]);
    std::fclose(f);
    return true;
}

// ---------------------------------------------------------------------------
//  Pretty-print
// ---------------------------------------------------------------------------
static void print_T(const char* label, const Mat3 R, const Vec3 P)
{
    std::printf("  %s\n", label);
    std::printf("    col 1 :  %10.6f  %10.6f  %10.6f\n",
                R[0][0], R[1][0], R[2][0]);
    std::printf("    col 2 :  %10.6f  %10.6f  %10.6f\n",
                R[0][1], R[1][1], R[2][1]);
    std::printf("    col 3 :  %10.6f  %10.6f  %10.6f\n",
                R[0][2], R[1][2], R[2][2]);
    std::printf("    col 4 :  %10.6f  %10.6f  %10.6f\n",
                P[0],    P[1],    P[2]);
}

// ---------------------------------------------------------------------------
//  Validation  against  transforma0.dat / transforma1.dat / transforma2.dat
// ---------------------------------------------------------------------------
static int do_check()
{
    Conserved C = compute_conserved();
    std::printf("============================================================\n"
                " Conserved quantities  (computed from before.pov):\n"
                "------------------------------------------------------------\n");
    std::printf("  P_mom = ( %.7f, %.7f, %.7f )\n",
                C.Pmom[0], C.Pmom[1], C.Pmom[2]);
    std::printf("  Vcm   = ( %.7f, %.7f, %.7f )\n",
                C.Vcm[0],  C.Vcm[1],  C.Vcm[2]);
    std::printf("  L_0   = ( %.7f, %.7f, %.7f )\n",
                C.L0[0],   C.L0[1],   C.L0[2]);

    Mat3 R; Vec3 P, w0;
    mat3_identity(R);
    P[0]=P[1]=P[2]=0.0;
    Vec3 Ls;  mat3_T_vec(R, C.L0, Ls);
    w0[0]=Ls[0]/I11; w0[1]=Ls[1]/I22; w0[2]=Ls[2]/I33;
    std::printf("  w_s(t=0) = ( %.8f, %.8f, %.8f )\n",
                w0[0], w0[1], w0[2]);

    std::printf("\n============================================================\n"
                " t = 0  (identity, written file 'transforma_check_0.dat')\n"
                "------------------------------------------------------------\n");
    write_T("transforma_check_0.dat", R, P);
    print_T("our T(0):", R, P);

    double dt = 1.0;
    for (int it = 1; it <= 2; ++it) {
        Mat3 Rn; Vec3 Pn;
        step(R, P, C, dt, Rn, Pn);
        mat3_copy(Rn, R);
        P[0]=Pn[0]; P[1]=Pn[1]; P[2]=Pn[2];

        char fname[64];
        std::snprintf(fname, sizeof(fname),
                      "transforma_check_%d.dat", it);
        write_T(fname, R, P);
        std::printf("\n============================================================\n"
                    " t = %d  (dt = %.2f, written '%s')\n"
                    "------------------------------------------------------------\n",
                    it, dt, fname);
        print_T("our T :", R, P);
    }
    std::printf("\n  >>>  compare with the reference files\n"
                "       transforma0.dat / transforma1.dat / transforma2.dat\n");
    return 0;
}

// ---------------------------------------------------------------------------
//  One-step driver  used  in the rendering loop
// ---------------------------------------------------------------------------
static int do_step(double dt)
{
    Conserved C = compute_conserved();
    Mat3 R; Vec3 P;
    if (!read_T("transforma.dat", R, P)) {
        std::fprintf(stderr,
            "update_T: cannot read transforma.dat\n");
        return 1;
    }
    Mat3 Rn; Vec3 Pn;
    step(R, P, C, dt, Rn, Pn);
    if (!write_T("transforma.dat", Rn, Pn)) {
        std::fprintf(stderr,
            "update_T: cannot write transforma.dat\n");
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------
//  Initialisation  --  write identity (R = I, P = 0) into transforma.dat
// ---------------------------------------------------------------------------
static int do_init()
{
    Mat3 R; Vec3 P; mat3_identity(R); P[0]=P[1]=P[2]=0;
    if (!write_T("transforma.dat", R, P)) {
        std::fprintf(stderr,
            "update_T: cannot write transforma.dat\n");
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------
//  Time-step study  (point #4 of the assignment).  Integrates with the
//  prescribed dt for nsteps and prints T(t_final) so we can compare
//  trajectories with different (dt, nsteps) products t_final = dt*nsteps.
//  Does NOT modify transforma.dat .
// ---------------------------------------------------------------------------
static int do_report(double dt, int nsteps)
{
    Conserved C = compute_conserved();
    Mat3 R; Vec3 P; mat3_identity(R); P[0]=P[1]=P[2]=0;
    Vec3 w_first = {0.0, 0.0, 0.0};
    for (int k = 1; k <= nsteps; ++k) {
        Mat3 Rn; Vec3 Pn; Vec3 w;
        step(R, P, C, dt, Rn, Pn, w);
        if (k == 1) { w_first[0]=w[0]; w_first[1]=w[1]; w_first[2]=w[2]; }
        mat3_copy(Rn, R);
        P[0]=Pn[0]; P[1]=Pn[1]; P[2]=Pn[2];
    }
    double t_final = dt * nsteps;
    std::printf("# dt = %.6f   nsteps = %d   t_final = %.3f\n",
                dt, nsteps, t_final);
    std::printf("# w_s (first step) = ( %.8f, %.8f, %.8f )\n",
                w_first[0], w_first[1], w_first[2]);
    print_T("T(t_final):", R, P);

    // Numerical "trace" of rotation:  for two rotation matrices  R_a  and
    // R_b that should represent the same rotation, the angle is given by
    // theta = acos((trace(R_a^T R_b) - 1) / 2). We also report the
    // rotation angle of R itself  (acos((trace(R) - 1)/2)).
    double tr = R[0][0] + R[1][1] + R[2][2];
    double ang = std::acos(std::max(-1.0, std::min(1.0, (tr - 1.0) / 2.0)));
    std::printf("# trace(R) = %.10f   ==>  rotation angle = %.8f rad\n\n",
                tr, ang);
    return 0;
}

// ---------------------------------------------------------------------------
//  main
// ---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    if (argc >= 2 && std::strcmp(argv[1], "--check") == 0) {
        return do_check();
    }
    if (argc >= 2 && std::strcmp(argv[1], "--init") == 0) {
        return do_init();
    }
    if (argc >= 4 && std::strcmp(argv[1], "--report") == 0) {
        double dt = std::atof(argv[2]);
        int nsteps = std::atoi(argv[3]);
        return do_report(dt, nsteps);
    }
    double dt = (argc >= 2) ? std::atof(argv[1]) : 0.25;
    return do_step(dt);
}
