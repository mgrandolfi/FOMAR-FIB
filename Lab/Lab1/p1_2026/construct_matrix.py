"""
Task A: Construct a rotation matrix from student ID 0481687.

Procedure:
  1. Form successive pairs of digits: (0,4), (8,1), (6,8)
  2. Reverse each pair: 40, 18, 86  =>  r = {0.40, 0.18, 0.86}
  3. Apply min(r, 1-r): {0.40, 0.18, 0.14}
  4. Assign: r11 = 0.40, r21 = 0.18  (column 1),  r12 = 0.14  (column 2)
  5. Complete via orthonormality constraints.
"""
import math

student_id = "0481687"
pairs = [(int(student_id[i]), int(student_id[i+1])) for i in range(0, len(student_id)-1, 2)]
print(f"Student ID: {student_id}")
print(f"Pairs: {pairs}")

r_vals = [int(f"{b}{a}") / 100 for a, b in pairs]
print(f"Reversed decimals r: {r_vals}")

assigned = [min(r, 1 - r) for r in r_vals]
print(f"Assigned min(r, 1-r): {assigned}")

v1, v2, v3 = assigned  # 0.40, 0.18, 0.14

# --- Step 1: Column 1 ---
r11 = v1   # 0.40
r21 = v2   # 0.18
r31 = -math.sqrt(1 - r11**2 - r21**2)  # negative sign chosen for variety
print(f"\nColumn 1: ({r11:.6f}, {r21:.6f}, {r31:.6f})")
print(f"  ||c1|| = {math.sqrt(r11**2 + r21**2 + r31**2):.6f}")

# --- Step 2: Column 2 ---
r12 = v3   # 0.14
# Orthogonality c1.c2 = 0:  r11*r12 + r21*r22 + r31*r32 = 0
# Unit norm:  r12^2 + r22^2 + r32^2 = 1
# From orthogonality:  r22 = -(r11*r12 + r31*r32) / r21
# Substituting into norm gives a quadratic in r32.

A_coeff = 1 + (r31 / r21)**2
B_coeff = 2 * r11 * r12 * r31 / r21**2
C_coeff = (r11 * r12 / r21)**2 + r12**2 - 1

discriminant = B_coeff**2 - 4 * A_coeff * C_coeff
sqrt_disc = math.sqrt(discriminant)

r32_a = (-B_coeff + sqrt_disc) / (2 * A_coeff)
r32_b = (-B_coeff - sqrt_disc) / (2 * A_coeff)

# Pick the solution where all elements are furthest from zero
solutions = []
for r32_candidate in [r32_a, r32_b]:
    r22_candidate = -(r11 * r12 + r31 * r32_candidate) / r21
    min_abs = min(abs(r12), abs(r22_candidate), abs(r32_candidate))
    solutions.append((r32_candidate, r22_candidate, min_abs))

solutions.sort(key=lambda x: -x[2])  # prefer larger minimum absolute value
r32, r22, _ = solutions[0]

print(f"\nColumn 2: ({r12:.6f}, {r22:.6f}, {r32:.6f})")
print(f"  ||c2|| = {math.sqrt(r12**2 + r22**2 + r32**2):.6f}")
print(f"  c1.c2  = {r11*r12 + r21*r22 + r31*r32:.6f}")

# --- Step 3: Column 3 = c1 x c2 ---
r13 = r21 * r32 - r31 * r22
r23 = r31 * r12 - r11 * r32
r33 = r11 * r22 - r21 * r12

print(f"\nColumn 3 (cross product): ({r13:.6f}, {r23:.6f}, {r33:.6f})")
print(f"  ||c3|| = {math.sqrt(r13**2 + r23**2 + r33**2):.6f}")
print(f"  c1.c3  = {r11*r13 + r21*r23 + r31*r33:.6f}")
print(f"  c2.c3  = {r12*r13 + r22*r23 + r32*r33:.6f}")

# --- Full matrix ---
R = [[r11, r12, r13],
     [r21, r22, r23],
     [r31, r32, r33]]

det = (r11*(r22*r33 - r23*r32) - r12*(r21*r33 - r23*r31) + r13*(r21*r32 - r22*r31))
print(f"\nRotation Matrix R:")
for row in R:
    print(f"  [{row[0]:10.6f}  {row[1]:10.6f}  {row[2]:10.6f}]")
print(f"det(R) = {det:.6f}")

all_nonzero = all(abs(R[i][j]) > 0.01 for i in range(3) for j in range(3))
print(f"All elements significantly non-zero: {all_nonzero}")

# --- Write rijxcolumnes (column-major) ---
with open("rijxcolumnes", "w") as f:
    f.write(f"  {r11:.4f},   {r21:.4f},  {r31:.4f},  {r12:.4f},   {r22:.4f},   {r32:.4f},   {r13:.4f},  {r23:.4f},   {r33:.4f}\n")

# --- Write rij.dat (row-major with labels) ---
with open("rij.dat", "w") as f:
    f.write(f"      {r11:.5f}     {r12:.5f}      {r13:.5f}    1a fila\n")
    f.write(f"      {r21:.5f}      {r22:.5f}     {r23:.5f}    2a fila\n")
    f.write(f"     {r31:.5f}      {r32:.5f}      {r33:.5f}    3a fila\n")

print("\nFiles written: rijxcolumnes, rij.dat")
