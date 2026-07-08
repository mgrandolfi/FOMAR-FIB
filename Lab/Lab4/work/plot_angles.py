#!/usr/bin/env python3
"""
Re-implementation in NumPy of the inverse-kinematic loop used by
jacobian_ik.cpp, used only to produce a plot of the time-history of
the nine internal angles in modes 3 and 4a.

The numerics here are equivalent (within floating-point precision) to
those of the C++ code, so the plot is fully consistent with the
animations delivered with the report.
"""
import numpy as np
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

N = 9
NF = 90
L_CLAMP = 1.56
D2R = np.pi / 180.0

# Initial DH table  (alpha, a, d, theta) -- only theta is updated.
INIT_THETA_DEG = np.array(
    [82.401, -27.108, -34.115, -16.356, -16.351, -14.031, -9.621, -3.542, -21.276]
)
A_LINK = np.array([0.0] + [2.0] * 8)
ALPHA = np.zeros(N)
D_OFF = np.zeros(N)


def build_T(alpha, a, d, theta):
    ca, sa = np.cos(alpha * D2R), np.sin(alpha * D2R)
    ct, st = np.cos(theta * D2R), np.sin(theta * D2R)
    return np.array(
        [
            [ct,       -st,        0.0, a],
            [ca * st,   ca * ct,  -sa, -d * sa],
            [sa * st,   sa * ct,   ca,  d * ca],
            [0.0,       0.0,       0.0, 1.0],
        ]
    )


def build_D(alpha, theta):
    ca, sa = np.cos(alpha * D2R), np.sin(alpha * D2R)
    ct, st = np.cos(theta * D2R), np.sin(theta * D2R)
    return np.array(
        [
            [-st,      -ct,        0.0, 0.0],
            [ ca * ct, -ca * st,   0.0, 0.0],
            [ sa * ct, -sa * st,   0.0, 0.0],
            [ 0.0,      0.0,       0.0, 0.0],
        ]
    )


T_C = build_T(0.0, L_CLAMP, 0.0, 0.0)


def kinematics(theta):
    Ts = [build_T(ALPHA[j], A_LINK[j], D_OFF[j], theta[j]) for j in range(N)]
    Ds = [build_D(ALPHA[j], theta[j]) for j in range(N)]
    return Ts, Ds


def forward(Ts):
    acc = np.eye(4)
    for t in Ts:
        acc = acc @ t
    return acc @ T_C


def jacobian(theta):
    Ts, Ds = kinematics(theta)
    Tw = forward(Ts)
    X = np.array([Tw[0, 3], Tw[1, 3], Tw[0, 0]])
    J = np.zeros((3, N))
    for j in range(N):
        acc = np.eye(4)
        for k in range(N):
            acc = acc @ (Ds[k] if k == j else Ts[k])
        DX = acc @ T_C
        J[0, j] = DX[0, 3]
        J[1, j] = DX[1, 3]
        J[2, j] = DX[0, 0]
    return J, X


def target_X(mode, i, Nf, d_digit=7):
    Y = -0.5
    Nx = 0.5
    if mode == "4b":
        x = 13.0 + (8.0 * i * i - 21.0 * i * Nf + d_digit * i * Nf) / (Nf * Nf)
    else:
        x = 13.0 + (4.0 - 13.0) * i / Nf
    return np.array([x, Y, Nx])


def run_mode(mode):
    theta = INIT_THETA_DEG.copy()
    out = np.zeros((NF + 1, N))
    out[0] = theta
    for i in range(1, NF + 1):
        J, X_now = jacobian(theta)
        if mode == "4a":
            J[:, 4] = 0.0
        A = J @ J.T
        B = np.linalg.inv(A)
        M = J.T @ B
        Xt = target_X(mode, i, NF)
        dX = Xt - X_now
        dth = M @ dX
        if mode == "4a":
            dth[4] = 0.0
        theta = theta + dth * (180.0 / np.pi)
        out[i] = theta
    return out


def main():
    th3 = run_mode("3")
    th4a = run_mode("4a")

    fig, ax = plt.subplots(figsize=(9, 5))
    colors = plt.cm.tab10(np.linspace(0, 1, N))
    for j in range(N):
        ax.plot(th3[:, j],  "--", color=colors[j], alpha=0.7, lw=1.2)
        ax.plot(th4a[:, j], "-",  color=colors[j], lw=1.5,
                label=fr"$\varphi_{{{j+1}}}$")
    ax.set_xlabel(r"frame index $i$")
    ax.set_ylabel(r"$\varphi_j(i)$  [deg]")
    ax.set_title("Time evolution of the nine internal angles -- "
                 "dashed = point 3, solid = point 4a")
    ax.grid(True, ls=":", alpha=0.5)
    ax.legend(ncol=3, loc="upper center", bbox_to_anchor=(0.5, -0.15))
    ax.set_xlim(0, NF)
    plt.tight_layout()
    plt.savefig("report_images/angles_p3_vs_p4a.pdf", bbox_inches="tight")
    plt.savefig("report_images/angles_p3_vs_p4a.png", bbox_inches="tight", dpi=140)
    print("saved report_images/angles_p3_vs_p4a.{pdf,png}")


if __name__ == "__main__":
    main()
