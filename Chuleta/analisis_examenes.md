# Analisis de patrones de finales FOMAR

Finales revisados: `finalQP2021.pdf`, `ExamenFinalFmar_Biblioteca.pdf` (2023), `final24.pdf`, `final_exam.pdf` (2025).

## Patron global

Todos los examenes revisados se pueden atacar con dos bloques:

1. Cinematica geometrica
   - Transformaciones homogeneas.
   - DH.
   - Coordenadas de puntos en distintos sistemas.
   - Jacobianos como derivadas de productos de matrices.
   - Contacto rueda/aro mediante minimo de altura.

2. Dinamica de solido rigido
   - Velocidad de un punto: `v = v0 + omega x r`.
   - Momento angular: `L = r x m v` y `L = I omega`.
   - Teorema de ejes paralelos.
   - Conservacion de momento angular en impactos.
   - Energia y Lagrange para rodadura.

## Plantillas mecanicas

### DH / transformaciones

1. Dibuja o declara frames.
2. Tabla DH: una fila por junta.
3. Escribe `T_0N = T_01 T_12 ... T_(N-1)N`.
4. Si piden un punto, multiplica `T p`.
5. Si piden coordenadas inversas, usa `T^{-1} = [R^T, -R^T p; 0, 1]`.

### Jacobiano

1. Define `X(theta)` como la columna de posicion o vector/eje que se controla.
2. Para `dX/dtheta_j`, sustituye la matriz de la junta `j` por su derivada.
3. Si hay restriccion, escribe `Delta X = J Delta theta`.
4. Si un incremento es conocido, pasalo al otro lado y resuelve las variables restantes.

### Rueda / aro en contacto

1. Punto generico: `P_gamma = (R cos gamma, R sin gamma, 0, 1)`.
2. Lab: `P_lab = T(q) P_gamma`.
3. Altura: componente vertical, normalmente `x`.
4. Contacto: minimizar altura con `dh/dgamma = 0`.
5. No deslizamiento: `dP_contact/dt = 0`.

### Impacto / momento angular

1. Elige origen `O` en el punto de contacto/impacto.
2. Antes: `L_O^- = M r_CM x v_CM + I_CM omega^-`.
3. Si el impulso externo pasa por `O`, `L_O^+ = L_O^-`.
4. Despues, si `O` es centro instantaneo: `L_O^+ = I_O omega^+`.
5. `I_O = I_CM + M((r.r)I - r r^T)`.
6. `omega^+ = I_O^{-1} L_O^+`, `v_CM^+ = omega^+ x r_CM`.

## Estimacion realista

Con 24h y partiendo de cero, una nota de teoria de 1 a 2 sobre 10 es realista si puedes llevar una chuleta y haces 2-3 finales antiguos de forma mecanica. Un 3 es posible si te salen DH/Jacobiano y una plantilla de dinamica sin bloquearte. Sin practicar y solo leyendo la chuleta, esperaria mas bien 0.5-1.5.

