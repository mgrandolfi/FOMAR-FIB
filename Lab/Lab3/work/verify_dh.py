"""
Verify Modified D-H forward kinematics for the 3-DOF manipulator
of FOMAR Lab 3.

DH table (modified / Craig convention):
   i | alpha_{i-1} | a_{i-1} |  d_i | theta_i
   1 |   0         |   0     |   0  |  phi_1
   2 |  90 deg     |  L1=1.5 |   0  |  phi_2
   3 |   0         |  L2=1.5 |   0  |  phi_3

The end of the third element (TCP) is at (L3, 0, 0) in frame {3}
with L3 = 1.56.

The transformation written in the same form as the POV-Ray source
(rotate Fi*z; translate D*z; rotate Alfa*x; translate A*x) is

   M_i = T_x(a_{i-1}) R_x(alpha_{i-1}) T_z(d_i) R_z(theta_i)

which equals R_x(alpha_{i-1}) T_x(a_{i-1}) R_z(theta_i) T_z(d_i)
because translations and rotations along the same axis commute.

This is the modified Denavit-Hartenberg convention (Craig, Khalil-Kleinfinger).
"""
import numpy as np

L1, L2, L3 = 1.5, 1.5, 1.56


def Rx(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[1, 0, 0, 0], [0, c, -s, 0], [0, s, c, 0], [0, 0, 0, 1]])


def Rz(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[c, -s, 0, 0], [s, c, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]])


def Tx(d):
    return np.array([[1, 0, 0, d], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]])


def Tz(d):
    return np.array([[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, d], [0, 0, 0, 1]])


def A_modDH(alpha_im1, a_im1, d_i, theta_i):
    """Modified D-H link transformation (frame i-1 -> frame i)."""
    return Rx(alpha_im1) @ Tx(a_im1) @ Rz(theta_i) @ Tz(d_i)


def fk(phi1, phi2, phi3):
    """Forward kinematics: returns (T01, T02, T03, TCP_in_base)."""
    T01 = A_modDH(0.0,            0.0, 0.0, phi1)
    T12 = A_modDH(np.pi / 2,      L1,  0.0, phi2)
    T23 = A_modDH(0.0,            L2,  0.0, phi3)
    T02 = T01 @ T12
    T03 = T02 @ T23
    tcp_local = np.array([L3, 0, 0, 1])
    tcp_base = T03 @ tcp_local
    return T01, T02, T03, tcp_base


def closed_form(phi1, phi2, phi3):
    """Planar-vertical closed form (after joint-1 azimuth)."""
    rh = L1 + L2 * np.cos(phi2) + L3 * np.cos(phi2 + phi3)
    z = L2 * np.sin(phi2) + L3 * np.sin(phi2 + phi3)
    x = rh * np.cos(phi1)
    y = rh * np.sin(phi1)
    return np.array([x, y, z])


def x3_in_base(phi1, phi2, phi3):
    """Direction of link 3 (x_3 axis) in the base frame {0}."""
    return np.array([np.cos(phi2 + phi3) * np.cos(phi1),
                     np.cos(phi2 + phi3) * np.sin(phi1),
                     np.sin(phi2 + phi3)])


def sphere_center(phi1, phi2, phi3, r=0.3):
    *_, tcp = fk(phi1, phi2, phi3)
    n = x3_in_base(phi1, phi2, phi3)
    return tcp[:3] + r * n, tcp[:3], n


def main():
    print("=" * 70)
    print("Configuration A: phi = (60, 70, 80) deg")
    print("=" * 70)
    a = np.deg2rad([60, 70, 80])
    T01, T02, T03, tcp = fk(*a)
    cf = closed_form(*a)
    sc, tcp3, n = sphere_center(*a)
    print(f"  T03 (last column = joint-3 origin):\n{T03}")
    print(f"  TCP (matrix):       ({tcp[0]:.4f}, {tcp[1]:.4f}, {tcp[2]:.4f})")
    print(f"  TCP (closed form):  ({cf[0]:.4f}, {cf[1]:.4f}, {cf[2]:.4f})")
    print(f"  Direction x3:       ({n[0]:.4f}, {n[1]:.4f}, {n[2]:.4f})")
    print(f"  Sphere center:      ({sc[0]:.4f}, {sc[1]:.4f}, {sc[2]:.4f})")
    print(f"  |sphere - TCP|:     {np.linalg.norm(sc - tcp3):.6f}  (should be 0.300)")

    print()
    print("=" * 70)
    print("Configuration B: phi = (30, 45, 60) deg")
    print("=" * 70)
    b = np.deg2rad([30, 45, 60])
    T01, T02, T03, tcp = fk(*b)
    cf = closed_form(*b)
    sc, tcp3, n = sphere_center(*b)
    print(f"  TCP (matrix):       ({tcp[0]:.4f}, {tcp[1]:.4f}, {tcp[2]:.4f})")
    print(f"  TCP (closed form):  ({cf[0]:.4f}, {cf[1]:.4f}, {cf[2]:.4f})")
    print(f"  Direction x3:       ({n[0]:.4f}, {n[1]:.4f}, {n[2]:.4f})")
    print(f"  Sphere center:      ({sc[0]:.4f}, {sc[1]:.4f}, {sc[2]:.4f})")
    print(f"  |sphere - TCP|:     {np.linalg.norm(sc - tcp3):.6f}  (should be 0.300)")

    print()
    print("=" * 70)
    print("Sanity check: home position (0, 0, 0)")
    print("=" * 70)
    z = np.deg2rad([0, 0, 0])
    *_, tcp = fk(*z)
    print(f"  TCP:                ({tcp[0]:.4f}, {tcp[1]:.4f}, {tcp[2]:.4f})  "
          f"(expected ({L1+L2+L3:.4f}, 0, 0))")


if __name__ == "__main__":
    main()
