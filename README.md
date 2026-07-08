# FOMAR — Física Orientada a la Modelització i l'Animació Realista (FIB · UPC)

Trabajo completo de la asignatura **FOMAR** de la Facultat d'Informàtica de Barcelona (UPC): las cinco prácticas de laboratorio con sus informes y código, el material de teoría y mis apuntes/chuleta de preparación del final.

FOMAR aporta la base física y matemática para modelar y animar de forma **físicamente realista** sistemas articulados (robots, esqueletos animados): cinemática con transformaciones homogéneas y Denavit-Hartenberg, jacobianos y cinemática inversa, dinámica del sólido rígido e integración numérica. Todo el trabajo práctico se implementa con **Python/C++ y POV-Ray** para generar las animaciones.

## Laboratorios (`Lab/`)

Cada práctica incluye el enunciado, mi **informe en LaTeX/PDF** y el código/animaciones generadas:

| Práctica | Contenido |
|---|---|
| **Lab 1 — Transformaciones y ángulos de Euler** | Construcción de matrices de rotación y transformación homogénea; composición de rotaciones Euler ZYX/XYZ en Python (`construct_matrix.py`, `euler_zyx.py`, `euler_xyz.py`). |
| **Lab 2 — Caracterización de la órbita de Ío alrededor de Júpiter** | Modelado y renderizado de la órbita con POV-Ray; escenas de construcción y tránsito con distintos observadores (vídeos incluidos). |
| **Lab 3 — Cinemática directa de un sistema articulado** | Sistemas de referencia Denavit-Hartenberg sobre una figura articulada y generación de la animación del movimiento. |
| **Lab 4 — Jacobiano y cinemática inversa** | Cálculo automático del **jacobiano** de un brazo excavadora (9 DOF) y resolución de cinemática inversa iterativa con pseudoinversa (`jacobian_ik.cpp`), control de posición y orientación de la pinza, con análisis de la evolución de los ángulos (`plot_angles.py`) y animaciones del resultado. |
| **Lab 5 — Dinámica / integración del movimiento** | Actualización de la matriz de transformación de un sólido rígido en rotación libre (`update_T.cpp`, escenario del asteroide Toutatis). |

## Teoría (`Teoria/`)

Apuntes y colecciones de problemas del curso: transformaciones homogéneas, Denavit-Hartenberg (con listas de problemas resueltos), jacobiano por pseudoinversa, dinámica del sólido rígido (tensor de inercia, Steiner, momento angular, energía) y ejercicios avanzados con solución. Incluye `00_LEEME_ORDEN_DE_ESTUDIO.md` con el orden de estudio recomendado según rentabilidad de cara al examen.

## Preparación del final (`Chuleta/` y `Finals/`)

- **`Finals/`** — cuatro exámenes finales de años anteriores (2021, 2023, 2024, 2025).
- **`Chuleta/mega_chuleta_fomar.tex/pdf`** — chuleta propia en LaTeX que condensa todo el curso en plantillas mecánicas de resolución (DH, jacobianos, contacto rueda/aro, momento angular e impactos, Lagrange).
- **`Chuleta/analisis_examenes.md`** — análisis propio de los patrones de los cuatro finales disponibles: qué bloques caen siempre y con qué plantilla se ataca cada tipo de problema.

---

*Mateus Grandolfi Albuquerque — [github.com/mgrandolfi](https://github.com/mgrandolfi)*
