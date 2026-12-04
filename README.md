# Cross Me - Bridge Crossing Challenge (Queue + Stack in C)

A menu-driven console game that demonstrates a **Queue (FIFO)** implemented as a **singly linked list** and a **Stack (LIFO)** implemented with a **fixed-size array**, with full **CRUD** operations on the waiting people.

> Activity: *DSA Game Challenges - Game 5: Cross Me (Bridge Crossing Challenge)*
> Data structure used: **Queue + Stack**

---

## 1. Problem Statement

**Story.** Seven people are waiting on the left bank of a bridge. They must all reach the right bank without destroying the bridge. Every crossing damages the bridge, and one person is heavy. The player decides the correct order using a queue and a temporary stack.

**What the program must provide**

1. A bridge with a health bar (starts at 100%) and a left and right bank.
2. Seven people in a queue, each with an ID and a weight (normal or heavy).
3. A queue for waiting people and a stack for temporary storage, both visible on screen.
4. Operations: Cross Bridge, Push to Stack, Pop from Stack, Move to Rear.

**Game rules**

1. People join the back of the queue (**ENQUEUE**). The front person gets the first turn (**DEQUEUE**). This is FIFO.
2. A normal person crossing reduces bridge life by **5%**. A heavy person (weight of 2 normal people) reduces it by **50%**.
3. The bridge must have enough life before someone crosses. If bridge life reaches zero, the game is over.
4. To handle a heavy person: DEQUEUE them and **PUSH** them onto the stack, let the other people cross, then **POP** them and ENQUEUE them at the rear of the queue.
5. Every successful crossing gives points. Efficient use of the stack gives bonus points. The player wins when everyone has crossed.

**Activity requirements covered**

| Requirement | Where it is done |
|---|---|
| Implement Stack / Queue | `Queue` (linked list) and `Stack` (array) in `src/cross_me.c` |
| Operations using arrays or linked lists | Queue -> linked list, Stack -> array |
| Menu-driven program | `main()` loop with options 0-9 |
| CRUD | Create = Add (1), Read = View (2), Update (3), Delete (4) |
| Proper output for each operation | Every operation prints what happened; see screenshots below |
| Tested with different inputs | 4 scripted test cases in `tests/`, screenshots below |

---

## 2. Schema (data structures)

![Schema](docs/schema.png)

```c
typedef struct { int id; char name[20]; int weight; int viaStack; } Person;
typedef struct Node  { Person data; struct Node *next; } Node;
typedef struct { Node *front, *rear; int size; } Queue;      // linked list
typedef struct { Person items[10]; int top; } Stack;          // array
typedef struct { int health, score, bonus, crossed, state; ... } Game;
```

**Scoring:** normal crossing +10, heavy crossing +30, **+20 bonus** if the heavy person was parked on the stack before crossing.

### Menu -> operation mapping

| Option | Action | Data-structure operation |
|---|---|---|
| 1 | Add person (**Create**) | `enqueue` |
| 2 | View queue, stack, bridge (**Read**) | list traversal / array scan |
| 3 | Update name / type (**Update**) | `queueFind` + edit node |
| 4 | Remove person (**Delete**) | `queueRemove` (delete node at any position) |
| 5 | Cross Bridge | `dequeue` |
| 6 | Push front person to stack | `dequeue` + `push` |
| 7 | Pop from stack to queue rear | `pop` + `enqueue` |
| 8 | Move front person to rear | `dequeue` + `enqueue` |
| 9 | Restart with 7 default people | clear + re-initialise |
| 0 | Exit | frees all queue nodes |

### Time complexity

| Operation | Complexity |
|---|---|
| enqueue / dequeue / push / pop | O(1) |
| view / find / update / delete by ID | O(n) |

---

## 3. How to build and run

```bash
# build (needs gcc)
make
# or: gcc -Wall -Wextra -std=c99 -o cross_me src/cross_me.c

./cross_me             # normal mode: menu shown every turn
./cross_me --brief     # menu shown only once

# run a prepared test scenario
./cross_me --brief < tests/test1_win.txt
```
Works on Linux, macOS and Windows (MinGW).

---

## 4. Output screenshots

### Home screen and menu
![Menu](docs/output_1_menu.png)

### Test 1 - Winning run (stack used for the heavy person)
Input: `tests/test1_win.txt`

![Test 1a](docs/output_2_view_and_cross.png)
![Test 1b](docs/output_3_win.png)

Final score = 90 crossing points + 20 stack bonus = **110**, bridge health left **20%**.

### Test 2 - CRUD (Create, Read, Update, Delete)
Input: `tests/test2_crud.txt`

![Test 2a](docs/output_4a_create_read.png)
![Test 2b](docs/output_4b_update_delete.png)

### Test 3 - Bridge collapses (Game Over)
Input: `tests/test3_collapse.txt` - a second heavy person is added and crosses with only 20% health left.

![Test 3](docs/output_5_collapse.png)

### Test 4 - Edge cases and LIFO order
Input: `tests/test4_edge.txt` - invalid input, invalid menu choice, invalid type, unknown IDs, pop on empty stack (underflow). Pushing P1, P2, P3 and popping returns them as P3, P2, P1 (**LIFO**).

![Test 4](docs/output_6_edge_cases.png)

---

## 5. Test summary

| # | Scenario | Expected | Result |
|---|---|---|---|
| 1 | Cross 3 normal, push heavy, cross 3, pop heavy, cross | Win, score 110, health 20% | Pass |
| 2 | Add 2 people, update P5, delete P9, delete/update unknown ID | List changes correctly, errors for unknown IDs | Pass |
| 3 | Extra heavy person at the rear | Bridge collapses, further moves blocked until restart | Pass |
| 4 | Bad input, empty-stack pop, stack order | Clear messages, no crash, LIFO order confirmed | Pass |

---

## 6. Repository structure

```
cross-me-dsa/
├── src/cross_me.c          # complete source code
├── tests/                  # input scripts used for the demos
├── docs/                   # schema + output screenshots (and the scripts that made them)
├── Makefile
└── README.md
```

## 7. Notes

- Names must be a single word (no spaces).
- Maximum 20 people in the game and 10 on the stack at one time.
- With these rules the total damage is the same in any order, so the stack's real value here is the **bonus score** and learning LIFO/FIFO behaviour.
- The screenshots in `docs/` are rendered from the real program output (`docs/make_screenshots.py`).
