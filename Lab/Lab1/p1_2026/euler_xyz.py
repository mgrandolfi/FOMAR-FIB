"""
Euler Angle Extraction from a Rotation Matrix.
Task D: XYZ ordering  =>  R = Rx(phi_x) * Ry(phi_y) * Rz(phi_z)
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

def euler_xyz(R):
    """
    Extract Euler angles for XYZ ordering:  R = Rx(phi_x) * Ry(phi_y) * Rz(phi_z)

    The symbolic product gives:
        r11 = cos(y)*cos(z)
        r12 = -cos(y)*sin(z)
        r13 = sin(y)
        r21 = sin(x)*sin(y)*cos(z) + cos(x)*sin(z)
        r22 = -sin(x)*sin(y)*sin(z) + cos(x)*cos(z)
        r23 = -sin(x)*cos(y)
        r31 = -cos(x)*sin(y)*cos(z) + sin(x)*sin(z)
        r32 = cos(x)*sin(y)*sin(z) + sin(x)*cos(z)
        r33 = cos(x)*cos(y)

    Extraction algorithm:
        phi_y = atan2(r13, sqrt(r11^2 + r12^2))
        phi_z = atan2(-r12, r11)
        phi_x = atan2(-r23, r33)
    """
    r11, r12, r13 = R[0]
    r21, r22, r23 = R[1]
    r31, r32, r33 = R[2]

    phi_y = math.atan2(r13, math.sqrt(r11**2 + r12**2))

    if abs(math.cos(phi_y)) > 1e-6:
        phi_z = math.atan2(-r12, r11)
        phi_x = math.atan2(-r23, r33)
    else:
        # Gimbal lock: phi_y = +/-pi/2
        phi_z = 0.0
        phi_x = math.atan2(r21, r22)

    return phi_x, phi_y, phi_z

def write_fisef(filename, phi_x_deg, phi_y_deg, phi_z_deg):
    """Write Euler angles (degrees) to file in POV-Ray format: phi_x, phi_y, phi_z."""
    with open(filename, "w") as f:
        f.write(f"     {phi_x_deg:.5f},     {phi_y_deg:.5f},     {phi_z_deg:.5f}\n")

def main():
    R = read_matrix("rijxcolumnes")

    phi_x, phi_y, phi_z = euler_xyz(R)

    phi_x_deg = math.degrees(phi_x)
    phi_y_deg = math.degrees(phi_y)
    phi_z_deg = math.degrees(phi_z)

    print("=== XYZ Euler Angles ===")
    print(f"  phi_x = {phi_x:.6f} rad = {phi_x_deg:.5f} deg")
    print(f"  phi_y = {phi_y:.6f} rad = {phi_y_deg:.5f} deg")
    print(f"  phi_z = {phi_z:.6f} rad = {phi_z_deg:.5f} deg")

    write_fisef("fisef_xyz.out", phi_x_deg, phi_y_deg, phi_z_deg)
    print("\nOutput written to fisef_xyz.out")

    print("\n=== Verification: Reconstructing R from Euler angles ===")
    cx, sx = math.cos(phi_x), math.sin(phi_x)
    cy, sy = math.cos(phi_y), math.sin(phi_y)
    cz, sz = math.cos(phi_z), math.sin(phi_z)

    R_check = [
        [cy*cz,          -cy*sz,            sy     ],
        [sx*sy*cz+cx*sz, -sx*sy*sz+cx*cz,  -sx*cy  ],
        [-cx*sy*cz+sx*sz, cx*sy*sz+sx*cz,   cx*cy  ]
    ]
    print("Reconstructed R:")
    for row in R_check:
        print(f"  [{row[0]:9.5f}  {row[1]:9.5f}  {row[2]:9.5f}]")

    max_err = max(abs(R[i][j] - R_check[i][j]) for i in range(3) for j in range(3))
    print(f"Max element-wise error: {max_err:.2e}")

if __name__ == "__main__":
    main()
