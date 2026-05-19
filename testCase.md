# How to Test Process Management

Use these steps and values to test the limits of the system. Enter these values when the program asks for a PID.

---

## 1. Testing: terminate_process(int pid)

**Normal Tests (Standard Use):**
*   **Delete Middle:** Create processes with PIDs 1, 2, and 3. Enter **2** to see if it deletes correctly and shifts the others.
*   **Delete Single:** Create only 1 process (PID 1). Enter **1**. The table should now be empty.

**Edge Tests (Boundaries):**
*   **Delete Front:** Create PIDs 1, 2, 3. Enter **1**. (Tests shifting everything left).
*   **Delete Back:** Create PIDs 1, 2, 3. Enter **3**. (Tests deleting the last entry).
*   **Full Table:** Create exactly 10 processes. Enter **1** or **10** to see if the system handles a full list correctly.

**Failure Tests (Breaking the system):**
*   **Empty Table:** Close the program and restart. Before creating any process, try to terminate PID **1**.
*   **Wrong PID:** Create PID 5. Try to terminate PID **99**.
*   **Invalid Numbers:** Try entering **-1** or a very large number like **2147483647**.

---

## 2. Testing: suspend_process(int pid)

**Normal Tests:**
*   **Standard Suspend:** Create a process (PID 1). Enter **1**. Its state should change to "Suspended".

**Edge & Failure Tests:**
*   **Double Suspend:** Suspend PID 1. Then, try to suspend PID **1** again. (Tests if the state machine gets confused).
*   **Missing PID:** Try to suspend PID **50** when it doesn't exist.
*   **Zero Test:** Try to suspend PID **0**.

---

## 3. Testing: resume_process(int pid)

**Normal Tests:**
*   **Standard Resume:** Suspend PID 1 first. Then use Resume and enter **1**. It should change back to "Ready".

**Edge & Failure Tests:**
*   **Resume Active:** Try to resume a process that is already "Ready" or "Running".
*   **Missing PID:** Try to resume PID **50** when it doesn't exist.
*   **Corrupt Resume:** Use a PID of a process that was never created.
