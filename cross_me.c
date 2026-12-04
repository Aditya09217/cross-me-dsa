/*
 * Cross Me - Bridge Crossing Challenge
 * ------------------------------------
 * Data structures : Queue (singly linked list, FIFO)
 *                   Stack (fixed-size array, LIFO)
 * Language        : C (C99)
 *
 * Build : gcc -Wall -Wextra -std=c99 -o cross_me src/cross_me.c
 * Run   : ./cross_me            (full menu every turn)
 *         ./cross_me --brief    (menu printed only once, useful for demos)
 */

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L   /* for fileno() under -std=c99 */
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#define IS_TTY(f) _isatty(_fileno(f))
#else
#include <unistd.h>
#define IS_TTY(f) isatty(fileno(f))
#endif

/* ------------------------------ constants ------------------------------ */
#define NAME_LEN     20
#define STACK_MAX    10      /* capacity of the temporary stack            */
#define MAX_PEOPLE   20      /* max people allowed in the whole game       */
#define NORMAL        1      /* weight of a normal person (1 unit)         */
#define HEAVY         2      /* weight of a heavy person (2 units)         */
#define NORMAL_COST   5      /* bridge damage for a normal person (%)      */
#define HEAVY_COST   50      /* bridge damage for a heavy person (%)       */

#define PLAYING 0
#define WON     1
#define LOST    2

/* ------------------------------ data types ----------------------------- */
typedef struct {
    int  id;
    char name[NAME_LEN];
    int  weight;      /* NORMAL or HEAVY                                   */
    int  viaStack;    /* 1 if this person has been parked on the stack     */
} Person;

typedef struct Node {            /* one queue node                         */
    Person       data;
    struct Node *next;
} Node;

typedef struct {                 /* queue = linked list with front + rear  */
    Node *front;
    Node *rear;
    int   size;
} Queue;

typedef struct {                 /* stack = array + top index              */
    Person items[STACK_MAX];
    int    top;                  /* index of top element, -1 when empty    */
} Stack;

typedef struct {                 /* overall game state                     */
    int health;                  /* bridge health in %                     */
    int score;                   /* points for crossings                   */
    int bonus;                   /* bonus points for smart stack usage     */
    int crossed;                 /* how many people have crossed           */
    int crossedIds[MAX_PEOPLE];  /* order in which people crossed          */
    int nextId;                  /* next auto-generated ID                 */
    int state;                   /* PLAYING / WON / LOST                   */
} Game;

static int g_brief = 0;          /* --brief flag                           */

/* ------------------------------ queue ops ------------------------------ */
void queueInit(Queue *q)           { q->front = q->rear = NULL; q->size = 0; }
int  queueEmpty(const Queue *q)    { return q->front == NULL; }

void enqueue(Queue *q, Person p) {
    Node *n = (Node *)malloc(sizeof(Node));
    if (!n) { printf("Memory allocation failed!\n"); exit(1); }
    n->data = p;
    n->next = NULL;
    if (q->rear) q->rear->next = n; else q->front = n;
    q->rear = n;
    q->size++;
}

int dequeue(Queue *q, Person *out) {
    if (queueEmpty(q)) return 0;
    Node *n = q->front;
    *out = n->data;
    q->front = n->next;
    if (!q->front) q->rear = NULL;
    free(n);
    q->size--;
    return 1;
}

Node *queueFind(const Queue *q, int id) {
    for (Node *n = q->front; n; n = n->next)
        if (n->data.id == id) return n;
    return NULL;
}

/* delete a person from ANY position in the queue (linked-list delete) */
int queueRemove(Queue *q, int id) {
    Node *prev = NULL, *cur = q->front;
    while (cur && cur->data.id != id) { prev = cur; cur = cur->next; }
    if (!cur) return 0;
    if (prev) prev->next = cur->next; else q->front = cur->next;
    if (cur == q->rear) q->rear = prev;
    free(cur);
    q->size--;
    return 1;
}

void queueClear(Queue *q) {
    Person tmp;
    while (dequeue(q, &tmp)) { }
}

/* ------------------------------ stack ops ------------------------------ */
void stackInit(Stack *s)           { s->top = -1; }
int  stackEmpty(const Stack *s)    { return s->top == -1; }
int  stackFull(const Stack *s)     { return s->top == STACK_MAX - 1; }

int push(Stack *s, Person p) {
    if (stackFull(s)) return 0;
    s->items[++s->top] = p;
    return 1;
}

int pop(Stack *s, Person *out) {
    if (stackEmpty(s)) return 0;
    *out = s->items[s->top--];
    return 1;
}

/* ------------------------------ helpers -------------------------------- */
const char *weightName(int w) { return w == HEAVY ? "Heavy " : "Normal"; }
int costOf(const Person *p)   { return p->weight == HEAVY ? HEAVY_COST : NORMAL_COST; }

int totalPeople(const Queue *q, const Stack *s) { return q->size + s->top + 1; }

void flushLine(void) { int c; while ((c = getchar()) != '\n' && c != EOF) { } }

int readInt(const char *prompt) {
    int v, r;
    printf("%s", prompt);
    while ((r = scanf("%d", &v)) != 1) {
        if (r == EOF) { printf("\n[input ended]\n"); exit(0); }
        flushLine();
        printf("  Invalid input. Please enter a number: ");
    }
    if (!IS_TTY(stdin)) printf("%d\n", v);   /* echo typed value when piped */
    return v;
}

void readName(const char *prompt, char *dst) {
    printf("%s", prompt);
    if (scanf("%19s", dst) != 1) { printf("\n[input ended]\n"); exit(0); }
    if (!IS_TTY(stdin)) printf("%s\n", dst);
}

/* ------------------------------ display -------------------------------- */
void showBridge(const Game *g) {
    int filled = g->health / 5;               /* 20 cells, 5 % each */
    printf("  Bridge health: [");
    for (int i = 0; i < 20; i++) putchar(i < filled ? '#' : '.');
    printf("] %d%%\n", g->health);
}

void showQueue(const Queue *q) {
    printf("  QUEUE (FIFO)  front -> rear\n");
    if (queueEmpty(q)) { printf("    (empty)\n"); return; }
    printf("    ID  Name                 Type\n");
    for (Node *n = q->front; n; n = n->next)
        printf("    P%-2d %-20s %s%s\n", n->data.id, n->data.name,
               weightName(n->data.weight),
               n->data.viaStack ? "  (was on stack)" : "");
}

void showStack(const Stack *s) {
    printf("  STACK (LIFO)  top first\n");
    if (stackEmpty(s)) { printf("    (empty)\n"); return; }
    for (int i = s->top; i >= 0; i--)
        printf("    %s P%-2d %-20s %s\n", i == s->top ? "TOP>" : "    ",
               s->items[i].id, s->items[i].name, weightName(s->items[i].weight));
}

void showCrossed(const Game *g) {
    printf("  Crossed (%d): ", g->crossed);
    if (g->crossed == 0) { printf("none yet\n"); return; }
    for (int i = 0; i < g->crossed; i++)
        printf("P%d%s", g->crossedIds[i], i < g->crossed - 1 ? " -> " : "\n");
}

void showStatus(const Game *g, const Queue *q, const Stack *s) {
    printf("\n------------------- GAME STATUS -------------------\n");
    showBridge(g);
    printf("  Score: %d   Bonus: %d   Total: %d\n", g->score, g->bonus, g->score + g->bonus);
    showQueue(q);
    showStack(s);
    showCrossed(g);
    printf("---------------------------------------------------\n");
}

void showMenu(void) {
    printf("\n================ CROSS ME - BRIDGE CHALLENGE ================\n");
    printf("  1. Add person to queue            (Create / Enqueue)\n");
    printf("  2. View queue, stack and bridge   (Read)\n");
    printf("  3. Update a person                (Update)\n");
    printf("  4. Remove person from queue       (Delete)\n");
    printf("  5. Cross Bridge                   (Dequeue front)\n");
    printf("  6. Push front person to Stack     (Dequeue + Push)\n");
    printf("  7. Pop from Stack to queue rear   (Pop + Enqueue)\n");
    printf("  8. Move front person to rear      (Dequeue + Enqueue)\n");
    printf("  9. Restart game with 7 default people\n");
    printf("  0. Exit\n");
    printf("=============================================================\n");
}

/* ------------------------------ game setup ----------------------------- */
void loadDefaults(Game *g, Queue *q, Stack *s) {
    static const char *names[7] = {"Asha", "Ben", "Chitra", "Dev", "Esha", "Farhan", "Gita"};
    queueClear(q);
    stackInit(s);
    memset(g, 0, sizeof(*g));
    g->health = 100;
    g->state  = PLAYING;
    g->nextId = 1;
    for (int i = 0; i < 7; i++) {
        Person p;
        p.id = g->nextId++;
        strncpy(p.name, names[i], NAME_LEN - 1);
        p.name[NAME_LEN - 1] = '\0';
        p.weight   = (i == 3) ? HEAVY : NORMAL;   /* Dev (P4) is heavy */
        p.viaStack = 0;
        enqueue(q, p);
    }
}

int gameActive(const Game *g) {
    if (g->state == LOST) { printf("  The bridge has collapsed. Choose 9 to restart.\n"); return 0; }
    if (g->state == WON)  { printf("  You already won! Choose 9 to play again.\n");       return 0; }
    return 1;
}

void checkWin(Game *g, const Queue *q, const Stack *s) {
    if (queueEmpty(q) && stackEmpty(s)) {
        g->state = WON;
        printf("\n  *** YOU WIN! Everyone crossed safely. ***\n");
        printf("  Crossing points: %d | Stack bonus: %d | FINAL SCORE: %d\n",
               g->score, g->bonus, g->score + g->bonus);
        printf("  Bridge health left: %d%%\n", g->health);
    }
}

/* ------------------------------ operations ----------------------------- */
void opAdd(Game *g, Queue *q, Stack *s) {
    if (totalPeople(q, s) >= MAX_PEOPLE) {
        printf("  Cannot add: the game allows at most %d people.\n", MAX_PEOPLE);
        return;
    }
    Person p;
    p.id = g->nextId;
    readName("  Enter name (no spaces): ", p.name);
    int w = readInt("  Type (1 = Normal, 2 = Heavy): ");
    if (w != NORMAL && w != HEAVY) { printf("  Invalid type. Person not added.\n"); return; }
    p.weight = w;
    p.viaStack = 0;
    g->nextId++;
    enqueue(q, p);
    printf("  ENQUEUE: P%d %s (%s) joined the rear of the queue.\n", p.id, p.name, weightName(p.weight));
}

void opUpdate(Queue *q) {
    if (queueEmpty(q)) { printf("  Queue is empty. Nothing to update.\n"); return; }
    int id = readInt("  Enter ID of the person to update: ");
    Node *n = queueFind(q, id);
    if (!n) { printf("  No person with ID P%d in the queue.\n", id); return; }
    readName("  New name (no spaces): ", n->data.name);
    int w = readInt("  New type (1 = Normal, 2 = Heavy): ");
    if (w != NORMAL && w != HEAVY) { printf("  Invalid type. Weight unchanged.\n"); return; }
    n->data.weight = w;
    printf("  UPDATED: P%d is now %s (%s).\n", n->data.id, n->data.name, weightName(n->data.weight));
}

void opDelete(Queue *q) {
    if (queueEmpty(q)) { printf("  Queue is empty. Nothing to remove.\n"); return; }
    int id = readInt("  Enter ID of the person to remove: ");
    Node *n = queueFind(q, id);
    if (!n) { printf("  No person with ID P%d in the queue.\n", id); return; }
    char name[NAME_LEN];
    strcpy(name, n->data.name);
    queueRemove(q, id);
    printf("  DELETED: P%d %s removed from the queue.\n", id, name);
}

void opCross(Game *g, Queue *q, Stack *s) {
    if (!gameActive(g)) return;
    Person p;
    if (!dequeue(q, &p)) {
        printf("  Queue is empty. %s\n", stackEmpty(s) ? "" : "Pop someone from the stack first (option 7).");
        return;
    }
    int cost = costOf(&p);
    printf("  DEQUEUE: P%d %s (%s) steps onto the bridge (damage %d%%)...\n",
           p.id, p.name, weightName(p.weight), cost);

    if (g->health - cost <= 0) {
        g->health = 0;
        g->state  = LOST;
        showBridge(g);
        printf("\n  *** GAME OVER! The bridge collapsed under P%d %s. ***\n", p.id, p.name);
        printf("  People who crossed: %d | Total score: %d\n", g->crossed, g->score + g->bonus);
        return;
    }
    g->health -= cost;
    int pts = (p.weight == HEAVY) ? 30 : 10;
    g->score += pts;
    printf("  P%d %s reached the right bank safely. +%d points\n", p.id, p.name, pts);
    if (p.weight == HEAVY && p.viaStack) {
        g->bonus += 20;
        printf("  BONUS +20: the heavy person was handled with the stack!\n");
    }
    g->crossedIds[g->crossed++] = p.id;
    showBridge(g);
    checkWin(g, q, s);
}

void opPush(Game *g, Queue *q, Stack *s) {
    if (!gameActive(g)) return;
    if (queueEmpty(q)) { printf("  Queue is empty. Nobody to push.\n"); return; }
    if (stackFull(s))  { printf("  Stack is full (%d). Pop someone first.\n", STACK_MAX); return; }
    Person p;
    dequeue(q, &p);
    p.viaStack = 1;
    push(s, p);
    printf("  DEQUEUE + PUSH: P%d %s waits on the stack.\n", p.id, p.name);
}

void opPop(Game *g, Queue *q, Stack *s) {
    if (!gameActive(g)) return;
    Person p;
    if (!pop(s, &p)) { printf("  Stack underflow: the stack is empty.\n"); return; }
    enqueue(q, p);
    printf("  POP + ENQUEUE: P%d %s returns to the rear of the queue.\n", p.id, p.name);
}

void opMoveToRear(Game *g, Queue *q) {
    if (!gameActive(g)) return;
    if (q->size < 2) { printf("  Need at least 2 people in the queue to move one to the rear.\n"); return; }
    Person p;
    dequeue(q, &p);
    enqueue(q, p);
    printf("  P%d %s moved from front to rear of the queue.\n", p.id, p.name);
}

/* --------------------------------- main -------------------------------- */
int main(int argc, char *argv[]) {
    Game  game;
    Queue queue;
    Stack stack;
    int   firstMenu = 1;

    if (argc > 1 && strcmp(argv[1], "--brief") == 0) g_brief = 1;

    queueInit(&queue);
    stackInit(&stack);
    loadDefaults(&game, &queue, &stack);

    printf("Welcome to CROSS ME!\n");
    printf("Seven people must cross a fragile bridge. Normal = -5%%, Heavy = -50%%.\n");
    printf("Use the queue (FIFO) and the stack (LIFO) to get everyone across.\n");

    int choice;
    do {
        if (!g_brief || firstMenu) showMenu();
        firstMenu = 0;
        choice = readInt("Enter your choice: ");
        switch (choice) {
            case 1: opAdd(&game, &queue, &stack);              break;
            case 2: showStatus(&game, &queue, &stack);         break;
            case 3: opUpdate(&queue);                          break;
            case 4: opDelete(&queue);                          break;
            case 5: opCross(&game, &queue, &stack);            break;
            case 6: opPush(&game, &queue, &stack);             break;
            case 7: opPop(&game, &queue, &stack);              break;
            case 8: opMoveToRear(&game, &queue);               break;
            case 9: loadDefaults(&game, &queue, &stack);
                    printf("  Game restarted with 7 default people.\n"); break;
            case 0: printf("Thanks for playing. Goodbye!\n");  break;
            default: printf("  Invalid choice. Please select 0-9.\n");
        }
    } while (choice != 0);

    queueClear(&queue);
    return 0;
}
