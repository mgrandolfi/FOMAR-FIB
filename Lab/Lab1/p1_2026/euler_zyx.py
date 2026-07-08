"""
Euler Angle Extraction from a Rotation Matrix.
Task B: ZYX ordering  =>  R = Rz(phi_z) * Ry(phi_y) * Rx(phi_x)
"""
import math

def read_matrix(filename):
    """Read rotation matrix from rijxcolumnes (column-major: col1, col2, col3)."""
    with open(filename) as f:
        vals = [float(x.strip()) for x in f.read().split(",")]
    r11, r21, r31, r12, r22, r32, r13, r23, r33 = vals
    R = [[r11, r12, r13],
         [r21, r22, r23],
         [r31, r32, r33]]
    return R

def verify_rotation_matrix(R):
    """Check orthonormality and determinant."""
    print("=== Rotation Matrix Verification ===")
    print("Matrix R:")
    for row in R:
        print(f"  [{row[0]:9.5f}  {row[1]:9.5f}  {row[2]:9.5f}]")

    cols = [[R[i][j] for i in range(3)] for j in range(3)]

    print("\nColumn norms (should all be 1.0):")
    for j, c in enumerate(cols):
        norm = math.sqrt(sum(x**2 for x in c))
        print(f"  ||col{j+1}|| = {norm:.6f}")

    print("\nColumn dot products (should all be 0.0):")
    for a, b in [(0,1), (0,2), (1,2)]:
        dot = sum(cols[a][i] * cols[b][i] for i in range(3))
        print(f"  col{a+1} . col{b+1} = {dot:.6f}")

    det = (R[0][0] * (R[1][1]*R[2][2] - R[1][2]*R[2][1])
         - R[0][1] * (R[1][0]*R[2][2] - R[1][2]*R[2][0])
         + R[0][2] * (R[1][0]*R[2][1] - R[1][1]*R[2][0]))
    print(f"\nDeterminant = {det:.6f} (should be 1.0)")
    return abs(det - 1.0) < 1e-3

def euler_zyx(R):
    """
    Extract Euler angles for ZYX ordering:  R = Rz(phi_z) * Ry(phi_y) * Rx(phi_x)

    The symbolic product gives:
        r11 = cos(z)*cos(y)
        r21 = sin(z)*cos(y)
        r31 = -sin(y)
        r12 = cos(z)*sin(y)*sin(x) - sin(z)*cos(x)
        r22 = sin(z)*sin(y)*sin(x) + cos(z)*cos(x)
        r32 = cos(y)*sin(x)
        r13 = cos(z)*sin(y)*cos(x) + sin(z)*sin(x)
        r23 = sin(z)*sin(y)*cos(x) - cos(z)*sin(x)
        r33 = cos(y)*cos(x)

    Extraction algorithm:
        phi_y = atan2(-r31, sqrt(r11^2 + r21^2))
        phi_x = atan2(r32, r33)
        phi_z = atan2(r21, r11)
    """
    r11, r12, r13 = R[0]
    r21, r22, r23 = R[1]
    r31, r32, r33 = R[2]

    phi_y = math.atan2(-r31, math.sqrt(r11**2 + r21**2))

    if abs(math.cos(phi_y)) > 1e-6:
        phi_x = math.atan2(r32, r33)
        phi_z = math.atan2(r21, r11)
    else:
        # Gimbal lock: phi_y = +/-pi/2, can only determine phi_z +/- phi_x
        phi_x = 0.0
        phi_z = math.atan2(-r12, r22)

    return phi_x, phi_y, phi_z

def write_fisef(filename, phi_z_deg, phi_y_deg, phi_x_deg):
    """Write Euler angles (degrees) to file in POV-Ray format: phi_z, phi_y, phi_x."""
    with open(filename, "w") as f:
        f.write(f"     {phi_z_deg:.5f},     {phi_y_deg:.5f},     {phi_x_deg:.5f}\n")

def main():
    R = read_matrix("rijxcolumnes")
    verify_rotation_matrix(R)

    phi_x, phi_y, phi_z = euler_zyx(R)

    phi_x_deg = math.degrees(phi_x)
    phi_y_deg = math.degrees(phi_y)
    phi_z_deg = math.degrees(phi_z)

    print("\n=== ZYX Euler Angles ===")
    print(f"  phi_x = {phi_x:.6f} rad = {phi_x_deg:.5f} deg")
    print(f"  phi_y = {phi_y:.6f} rad = {phi_y_deg:.5f} deg")
    print(f"  phi_z = {phi_z:.6f} rad = {phi_z_deg:.5f} deg")

    write_fisef("fisef.out", phi_z_deg, phi_y_deg, phi_x_deg)
    print("\nOutput written to fisef.out")

    print("\n=== Verification: Reconstructing R from Euler angles ===")
    cx, sx = math.cos(phi_x), math.sin(phi_x)
    cy, sy = math.cos(phi_y), math.sin(phi_y)
    cz, sz = math.cos(phi_z), math.sin(phi_z)

    R_check = [
        [cz*cy,  cz*sy*sx - sz*cx,  cz*sy*cx + sz*sx],
        [sz*cy,  sz*sy*sx + cz*cx,  sz*sy*cx - cz*sx],
        [ -sy,         cy*sx,              cy*cx      ]
    ]
    print("Reconstructed R:")
    for row in R_check:
        print(f"  [{row[0]:9.5f}  {row[1]:9.5f}  {row[2]:9.5f}]")

    max_err = max(abs(R[i][j] - R_check[i][j]) for i in range(3) for j in range(3))
    print(f"Max element-wise error: {max_err:.2e}")

if __name__ == "__main__":
    main()
