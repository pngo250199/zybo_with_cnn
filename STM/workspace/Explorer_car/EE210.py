

# Import NumPy for numerical and matrix calculations
import numpy as np

# Import Matplotlib for plotting graphs
import matplotlib.pyplot as plt

# Import solve_ivp for solving differential equations
from scipy.integrate import solve_ivp


# =====================================================
# Task 2: Linearized State-Space Model
# =====================================================

# Define gravitational acceleration in meters per second squared
g = 9.81

# Define the equilibrium hovering position in meters
X0 = 0.05

# Define the equilibrium electromagnet current in amperes
I0 = 1.0

# Calculate the lower-left element of matrix A
# A21 = 2g / X0
A21 = 2.0 * g / X0

# Calculate the lower element of matrix B
# B21 = -2g / I0
B21 = -2.0 * g / I0

# Create the linearized state matrix A
A = np.array([
    [0.0, 1.0],
    [A21, 0.0]
])

# Create the input matrix B
B = np.array([
    [0.0],
    [B21]
])

# Create the output matrix C
# The sensor measures position only
C = np.array([
    [1.0, 0.0]
])

# Create the direct transmission matrix D
# There is no direct input-to-output connection
D = np.array([
    [0.0]
])

# Display the state-space matrices
print("========== Task 2: State-Space Matrices ==========")

# Display matrix A
print("\nA =")
print(A)

# Display matrix B
print("\nB =")
print(B)

# Display matrix C
print("\nC =")
print(C)

# Display matrix D
print("\nD =")
print(D)


# =====================================================
# Task 3: Open-Loop Stability
# =====================================================

# Calculate the open-loop eigenvalues of A
open_loop_eigenvalues = np.linalg.eigvals(A)

# Display the open-loop eigenvalues
print("\n========== Task 3: Open-Loop Stability ==========")

print("\nOpen-loop eigenvalues:")
print(open_loop_eigenvalues)

# Check whether every eigenvalue has a negative real part
if np.all(np.real(open_loop_eigenvalues) < 0):
    print("The open-loop system is stable.")
else:
    print("The open-loop system is unstable.")


# =====================================================
# Task 3: Controllability
# =====================================================

# Calculate AB
AB = A @ B

# Build the controllability matrix:
# Controllability = [B AB]
Controllability = np.hstack((B, AB))

# Calculate the determinant of the controllability matrix
det_controllability = np.linalg.det(Controllability)

# Set a small tolerance for floating-point calculations
tolerance = 1e-10

# Determine controllability using the determinant
if abs(det_controllability) > tolerance:
    rank_controllability = 2
    controllability_result = "The system is controllable."
else:
    rank_controllability = np.linalg.matrix_rank(Controllability)
    controllability_result = "The system is not fully controllable."

# Display controllability results
print("\n========== Controllability ==========")

# Display AB
print("\nAB =")
print(AB)

# Display the controllability matrix
print("\nControllability matrix [B AB] =")
print(Controllability)

# Display the determinant
print("\nDeterminant of controllability matrix =")
print(det_controllability)

# Display the rank
print("\nRank of controllability matrix =")
print(rank_controllability)

# Display the conclusion
print(controllability_result)


# =====================================================
# Task 3: Observability
# =====================================================

# Calculate CA
CA = C @ A

# Build the observability matrix:
# Observability = [C; CA]
Observability = np.vstack((C, CA))

# Calculate the determinant of the observability matrix
det_observability = np.linalg.det(Observability)

# Determine observability using the determinant
if abs(det_observability) > tolerance:
    rank_observability = 2
    observability_result = "The system is observable."
else:
    rank_observability = np.linalg.matrix_rank(Observability)
    observability_result = "The system is not fully observable."

# Display observability results
print("\n========== Observability ==========")

# Display CA
print("\nCA =")
print(CA)

# Display the observability matrix
print("\nObservability matrix [C; CA] =")
print(Observability)

# Display the determinant
print("\nDeterminant of observability matrix =")
print(det_observability)

# Display the rank
print("\nRank of observability matrix =")
print(rank_observability)

# Display the conclusion
print(observability_result)


# =====================================================
# Task 4: Direct Algebraic Controller Design
# =====================================================

# Ask the user to enter the first desired closed-loop pole
lambda_1 = -20

# Ask the user to enter the second desired closed-loop pole
lambda_2 = -25

# Warn the user if one or both selected poles are not stable
if lambda_1 < 0 and lambda_2 < 0:
    print("Both desired poles are stable.")
else:
    print("Warning: At least one desired pole is not stable.")

# Create the desired characteristic polynomial:
# (s - lambda_1)(s - lambda_2)
desired_polynomial = np.poly([lambda_1, lambda_2])

# Extract the coefficient of s
desired_a1 = desired_polynomial[1]

# Extract the constant coefficient
desired_a0 = desired_polynomial[2]

# Extract the scalar a from A
# A has the form [[0, 1], [a, 0]]
a = A[1, 0]

# Extract the scalar b from B
# B has the form [[0], [b]]
b = B[1, 0]

# Calculate k2 by matching the coefficient of s
# b*k2 = desired_a1
k2 = desired_a1 / b

# Calculate k1 by matching the constant coefficient
# -a + b*k1 = desired_a0
k1 = (desired_a0 + a) / b

# Create the feedback gain matrix K
K = np.array([
    [k1, k2]
])

# Calculate the closed-loop matrix:
# Acl = A - BK
Acl = A - B @ K

# Calculate the closed-loop eigenvalues
closed_loop_eigenvalues = np.linalg.eigvals(Acl)

# Calculate the closed-loop characteristic polynomial
closed_loop_polynomial = np.poly(closed_loop_eigenvalues)

# Display Task 4 results
print("\n========== Task 4: Controller Design ==========")

# Display the desired polynomial
print("\nDesired characteristic polynomial:")
print(desired_polynomial)

# Display k1
print("\nk1 =")
print(k1)

# Display k2
print("\nk2 =")
print(k2)

# Display K
print("\nFeedback gain K =")
print(K)

# Display the closed-loop matrix
print("\nClosed-loop matrix Acl = A - BK:")
print(Acl)

# Display the closed-loop eigenvalues
print("\nClosed-loop eigenvalues:")
print(closed_loop_eigenvalues)

# Display the closed-loop characteristic polynomial
print("\nClosed-loop characteristic polynomial:")
print(np.real_if_close(closed_loop_polynomial))


# =====================================================
# Task 4: Open-Loop and Closed-Loop Simulation
# =====================================================

#these 2 lines inintial the delta x(t) of the system, the initial 
# position deviation is 0.001 m and the initial velocity deviation is 0 m/s, which means that the ball 
# is initially displaced from its equilibrium position by 0.001 m and has no initial velocity.
# Define the initial position deviation in meters
initial_position_deviation = 0.001

# Define the initial velocity deviation in meters per second
initial_velocity_deviation = 0.0


# Create the initial state vector
delta_x_initial = np.array([
    initial_position_deviation, #position is 0.001
    initial_velocity_deviation #velocity is 0.0
])

# Define the simulation start time
t_start = 0.0

# Define the simulation end time
t_end = 0.5

# Define the number of time points
number_of_points = 1000 # Number of time points for simulation, can be modify into 1000, 2000, 5000, etc. 
#                          depending on the desired resolution of the simulation

# Create evenly spaced time values
time = np.linspace(
    t_start,
    t_end,
    number_of_points
)


# Define the open-loop state equation:
# delta_x_dot = A delta_x
def open_loop_system(t, delta_x):

    # Return the open-loop state derivative
    return A @ delta_x #delta x 1 dot(t) = A delta(xt)


# Define the closed-loop state equation:
# delta_x_dot = Acl delta_x
def closed_loop_system(t, delta_x):

    # Return the closed-loop state derivative
    return Acl @ delta_x #delta x 1 dot(t) = Acl delta(xt)


# Numerically solve the open-loop equation:
# delta_x_dot = A @ delta_x
# The solver starts at delta_x_initial and runs from t_start to t_end.
# Results are saved at the time values in time.
open_loop_response = solve_ivp(
    open_loop_system,
    [t_start, t_end],
    delta_x_initial,
    t_eval=time
)

# Numerically solve the closed-loop equation:
# delta_x_dot = Acl @ delta_x
# The same initial condition and time interval are used for comparison.
closed_loop_response = solve_ivp(
    closed_loop_system,
    [t_start, t_end],
    delta_x_initial,
    t_eval=time
)

#solve_ivp is a function from the scipy.integrate module that 
# numerically solves initial value problems for ordinary differential equations (ODEs).

# =====================================================
# Figure 1: Position and Velocity Versus Time
# =====================================================

# Create a figure with two rows and two columns
fig1, axes = plt.subplots(
    2,
    2,
    figsize=(12, 8)
)

# Plot open-loop position deviation
axes[0, 0].plot(
    open_loop_response.t,
    open_loop_response.y[0],
    color="red",
    linewidth=2
)

# Add the open-loop position title
axes[0, 0].set_title("Open-Loop Position Deviation")

# Label the horizontal axis
axes[0, 0].set_xlabel("Time (s)")

# Label the vertical axis
axes[0, 0].set_ylabel(r"$\delta x_1$ (m)")

# Add grid lines
axes[0, 0].grid(True)


# Plot open-loop velocity deviation
axes[1, 0].plot(
    open_loop_response.t,
    open_loop_response.y[1],
    color="red",
    linewidth=2
)

# Add the open-loop velocity title
axes[1, 0].set_title("Open-Loop Velocity Deviation")

# Label the horizontal axis
axes[1, 0].set_xlabel("Time (s)")

# Label the vertical axis
axes[1, 0].set_ylabel(r"$\delta x_2$ (m/s)")

# Add grid lines
axes[1, 0].grid(True)


# Plot closed-loop position deviation
axes[0, 1].plot(
    closed_loop_response.t,
    closed_loop_response.y[0],
    color="blue",
    linewidth=2
)

# Add the closed-loop position title
axes[0, 1].set_title("Closed-Loop Position Deviation")

# Label the horizontal axis
axes[0, 1].set_xlabel("Time (s)")

# Label the vertical axis
axes[0, 1].set_ylabel(r"$\delta x_1$ (m)")

# Add grid lines
axes[0, 1].grid(True)


# Plot closed-loop velocity deviation
axes[1, 1].plot(
    closed_loop_response.t,
    closed_loop_response.y[1],
    color="blue",
    linewidth=2
)

# Add the closed-loop velocity title
axes[1, 1].set_title("Closed-Loop Velocity Deviation")

# Label the horizontal axis
axes[1, 1].set_xlabel("Time (s)")

# Label the vertical axis
axes[1, 1].set_ylabel(r"$\delta x_2$ (m/s)")

# Add grid lines
axes[1, 1].grid(True)


# Add one title for the entire figure
fig1.suptitle("Open-Loop and Closed-Loop Time Responses")

# Adjust the graph spacing
fig1.tight_layout(rect=[0, 0, 1, 0.95])

# Display Figure 1
plt.show()



#----explain the graphs
#- graph 1 showing the time response of the system, with position and velocity. 
#for the open loop system since its unstable so the position and velocity going to infinity
#for the closed loop system since its stable so the position and velocity going to zero, and the positive 
#direction is down so when magnet pull the ball up, velocity will be negative, and when the ball is falling down, velocity will be positive
#to the equilibrium point, the velocity will be zero and the acceleration will be zero

