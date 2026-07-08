"""
Generate an annotated 2-D side-view diagram of the manipulator with the
modified Denavit-Hartenberg reference frames placed on the kinematic
chain.  Conventions:

  * Frame {i} is rigidly attached to link i (Craig's modified D-H).
  * z_i is the joint-(i+1) axis in classical notation -- here we use the
    Craig convention where z_i is the axis of joint i.  Equivalently:
      - z_1 is the axis of joint 1  (vertical)
      - z_2 is the axis of joint 2  (perpendicular to the plane shown)
      - z_3 is the axis of joint 3  (parallel to z_2, into the page)
  * x_i is along the common normal from z_i to z_{i+1}.

Because z_2 and z_3 are perpendicular to the side view, they are drawn as
"into the page" markers (circle with cross).
"""
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import numpy as np

L1, L2, L3 = 1.5, 1.5, 1.56

# Side view: x_world horizontal in the plane of motion, z_world up.
# We use illustrative angles only for the figure (not the actual home
# position) so the joints are visually separated.
phi2_view = 50.0   # deg
phi3_view = 60.0   # deg

p1 = np.array([0.0, 0.0])                 # joint 1
p2 = p1 + np.array([L1, 0.0])             # joint 2

a2 = np.deg2rad(phi2_view)
p3 = p2 + L2 * np.array([np.cos(a2), np.sin(a2)])

a3 = a2 + np.deg2rad(phi3_view)
p4 = p3 + L3 * np.array([np.cos(a3), np.sin(a3)])

fig, ax = plt.subplots(figsize=(11, 7.2))

# Floor / ground line (visualisation only)
ax.axhline(0, color="0.7", linewidth=0.8, zorder=0)

# Vertical post that hosts joint 1
ax.add_patch(mpatches.FancyBboxPatch((-0.13, -0.4), 0.26, 0.85,
                                     boxstyle="round,pad=0.02",
                                     fc="#d8d2c2", ec="0.3", zorder=2))

def draw_link(p_a, p_b, label, label_off=0.20):
    ax.plot([p_a[0], p_b[0]], [p_a[1], p_b[1]],
            color="#8b7355", linewidth=11, solid_capstyle="round", zorder=3)
    mid = 0.5 * (p_a + p_b)
    direction = (p_b - p_a)
    nrm = direction / np.linalg.norm(direction)
    perp = np.array([-nrm[1], nrm[0]])
    txt_pos = mid + label_off * perp
    ax.text(txt_pos[0], txt_pos[1], label,
            ha="center", va="center", fontsize=14,
            bbox=dict(fc="white", ec="none", alpha=0.85, pad=1.5))

draw_link(p1, p2, r"$L_1=1.5$")
draw_link(p2, p3, r"$L_2=1.5$")
draw_link(p3, p4, r"$L_3=1.56$")

# Joint markers
for p, name in zip([p1, p2, p3], ["1", "2", "3"]):
    ax.plot(*p, "o", ms=11, color="#3c3c3c", zorder=5)

# Tip
ax.plot(*p4, "o", ms=8, color="#a02020", zorder=5)
ax.text(p4[0] + 0.06, p4[1] + 0.08, "TCP", color="#a02020",
        fontsize=11, fontweight="bold")

# ---------- helpers for arrows ----------
def arrow(o, vec, color, lw=2.2):
    o = np.asarray(o, float)
    e = o + np.asarray(vec, float)
    ax.annotate("", xy=e, xytext=o,
                arrowprops=dict(arrowstyle="->", color=color, lw=lw))

def into_page(o, r=0.07, color="blue"):
    """Draw a circle-with-cross to indicate vector into the page."""
    o = np.asarray(o, float)
    ax.add_patch(mpatches.Circle(o, r, fc="white", ec=color, lw=1.6, zorder=6))
    d = r / np.sqrt(2) * 0.85
    ax.plot([o[0]-d, o[0]+d], [o[1]-d, o[1]+d], color=color, lw=1.6, zorder=7)
    ax.plot([o[0]-d, o[0]+d], [o[1]+d, o[1]-d], color=color, lw=1.6, zorder=7)

# ---------- Frame {0} = Frame {1} (since a_0 = alpha_0 = d_1 = 0) ----------
ax.text(p1[0] - 0.55, p1[1] + 0.1, r"$\{0\}\equiv\{1\}$",
        fontsize=14, fontweight="bold")
arrow(p1, [0.55, 0.0], "red")
arrow(p1, [0.0, 0.55], "blue")
ax.text(p1[0] + 0.58, p1[1] - 0.05, r"$x_0\!=\!x_1$",
        color="red", fontsize=12)
ax.text(p1[0] - 0.04, p1[1] + 0.65, r"$z_0\!=\!z_1$",
        color="blue", fontsize=12)

# rotation arrow for phi_1 about z_0 (drawn around the post)
ax.annotate("", xy=(0.30, 0.40), xytext=(-0.30, 0.40),
            arrowprops=dict(arrowstyle="->",
                            connectionstyle="arc3,rad=0.7",
                            color="green", lw=1.7))
ax.text(0.0, 0.95, r"$\varphi_1$", color="green", fontsize=14,
        ha="center")

# ---------- Frame {2} ----------
# x_2 along link 2
nrm2 = np.array([np.cos(a2), np.sin(a2)])
prp2 = np.array([-nrm2[1], nrm2[0]])
arrow(p2, 0.55 * nrm2, "red")
ax.text(*(p2 + 0.62 * nrm2 + np.array([0.0, -0.05])),
        r"$x_2$", color="red", fontsize=12)
# z_2 into the page (perpendicular to the side view)
into_page(p2 + 0.45 * prp2, color="blue")
ax.text(*(p2 + 0.45 * prp2 + np.array([0.13, 0.05])),
        r"$z_2 \otimes$", color="blue", fontsize=12)
ax.text(p2[0] - 0.18, p2[1] - 0.30, r"$\{2\}$",
        fontsize=14, fontweight="bold")
ax.text(p2[0] - 0.05, p2[1] + 0.35, r"$\varphi_2$",
        color="green", fontsize=14)

# ---------- Frame {3} ----------
nrm3 = np.array([np.cos(a3), np.sin(a3)])
prp3 = np.array([-nrm3[1], nrm3[0]])
arrow(p3, 0.55 * nrm3, "red")
ax.text(*(p3 + 0.65 * nrm3 + np.array([-0.05, -0.1])),
        r"$x_3$", color="red", fontsize=12)
into_page(p3 + 0.45 * prp3, color="blue")
ax.text(*(p3 + 0.45 * prp3 + np.array([0.13, 0.05])),
        r"$z_3 \otimes$", color="blue", fontsize=12)
ax.text(p3[0] + 0.20, p3[1] - 0.05, r"$\{3\}$",
        fontsize=14, fontweight="bold")
ax.text(p3[0] - 0.10, p3[1] + 0.45, r"$\varphi_3$",
        color="green", fontsize=14)

# Joint axis line for joint 1 (z_1 along the post)
ax.plot([0, 0], [-0.4, 0.85], "--", color="blue", lw=1.0, alpha=0.6)

# Annotations for L1 / a_1, L2 / a_2 (which equal the link lengths in our
# table since d_i = 0 throughout)
ax.annotate("", xy=p2, xytext=p1,
            arrowprops=dict(arrowstyle="<->", color="black", lw=0.8))
ax.text(0.5 * (p1[0] + p2[0]), -0.20, r"$a_1\!=\!L_1$",
        ha="center", fontsize=11, color="black")

ax.set_xlim(-0.9, 4.2)
ax.set_ylim(-0.7, 3.3)
ax.set_aspect("equal")
ax.grid(True, linestyle=":", alpha=0.4)
ax.set_xlabel("x  (radial direction in the plane of motion)")
ax.set_ylabel("z  (vertical)")
ax.set_title(r"D-H frame assignment for the 3-DOF manipulator (modified D-H)"
             "\n"
             r"Side view; $z_1$ vertical, $z_2$ and $z_3$ into the page "
             r"($\otimes$)")

plt.tight_layout()
plt.savefig("/home/maziu/uni/FOMAR-FIB/Lab/Lab3/work/report_images/dh_frames.png",
            dpi=160, bbox_inches="tight")
print("Wrote dh_frames.png")
