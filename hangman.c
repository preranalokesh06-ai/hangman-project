/*
 * ============================================================
 *              HANGMAN WORD GAME  (Mini Project)
 *   Subject     : Data Structures and Applications
 *   Concept     : Binary Search Tree (BST)
 *   Language    : C
 * ============================================================
 *  All words are stored in a Binary Search Tree, in
 *  alphabetical order. The game picks a random word from
 *  the tree and the player guesses it letter by letter.
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX_WORD  30
#define MAX_HINT  60
#define MAX_LIVES 6

/* Colour codes for the terminal user interface */
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"

/* ---------- Structure of one BST node ---------- */
struct Node {
    char word[MAX_WORD];
    char hint[MAX_HINT];
    struct Node *left;
    struct Node *right;
};

/* ---------- Create a new node ---------- */
struct Node* createNode(char word[], char hint[]) {
    struct Node *newNode = (struct Node*) malloc(sizeof(struct Node));
    strcpy(newNode->word, word);
    strcpy(newNode->hint, hint);
    newNode->left = NULL;
    newNode->right = NULL;
    return newNode;
}

/* ---------- Insert a word into the BST ---------- */
/* Smaller words go to the left, bigger words go to the right */
struct Node* insert(struct Node *root, char word[], char hint[]) {
    if (root == NULL)
        return createNode(word, hint);

    if (strcmp(word, root->word) < 0)
        root->left = insert(root->left, word, hint);
    else if (strcmp(word, root->word) > 0)
        root->right = insert(root->right, word, hint);

    return root;   /* duplicate words are not inserted */
}

/* ---------- Search for a word in the BST ---------- */
struct Node* search(struct Node *root, char word[]) {
    if (root == NULL || strcmp(word, root->word) == 0)
        return root;

    if (strcmp(word, root->word) < 0)
        return search(root->left, word);
    else
        return search(root->right, word);
}

/* ---------- Count total words in the BST ---------- */
int countNodes(struct Node *root) {
    if (root == NULL)
        return 0;
    return 1 + countNodes(root->left) + countNodes(root->right);
}

/* ---------- Get the k-th word using inorder traversal ---------- */
/* Used to pick a random word from the tree */
struct Node* getKthWord(struct Node *root, int *k) {
    if (root == NULL)
        return NULL;

    struct Node *leftResult = getKthWord(root->left, k);
    if (leftResult != NULL)
        return leftResult;

    if (*k == 0)
        return root;
    (*k)--;

    return getKthWord(root->right, k);
}

/* ---------- Display all words (inorder = alphabetical) ---------- */
void displayWords(struct Node *root, int *num) {
    if (root == NULL)
        return;
    displayWords(root->left, num);
    (*num)++;
    printf("   %2d. %-12s - %s\n", *num, root->word, root->hint);
    displayWords(root->right, num);
}

/* ---------- Free all nodes of the BST ---------- */
void freeTree(struct Node *root) {
    if (root == NULL)
        return;
    freeTree(root->left);
    freeTree(root->right);
    free(root);
}

/* ================= USER INTERFACE FUNCTIONS ================= */

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    int c;
    printf("\n   Press Enter to continue...");
    while ((c = getchar()) != '\n' && c != EOF);   /* clear old input */
    getchar();
}

void printTitle() {
    printf(BLUE);
    printf("   ==========================================\n");
    printf("   ||         H A N G M A N   G A M E      ||\n");
    printf("   ||      ( Using Binary Search Tree )    ||\n");
    printf("   ==========================================\n");
    printf(RESET);
}

/* Draws the hangman: one more body part for every wrong guess */
void drawHangman(int wrong) {
    printf(YELLOW);
    printf("        +-----+\n");
    printf("        |     |\n");
    printf("        |     %c\n",   wrong >= 1 ? 'O'  : ' ');
    printf("        |    %c%c%c\n", wrong >= 3 ? '/'  : ' ',
                                    wrong >= 2 ? '|'  : ' ',
                                    wrong >= 4 ? '\\' : ' ');
    printf("        |    %c %c\n",  wrong >= 5 ? '/'  : ' ',
                                    wrong >= 6 ? '\\' : ' ');
    printf("        |\n");
    printf("     =======\n\n");
    printf(RESET);
}

/* ======================== GAME ============================== */

void playGame(struct Node *root, int *wins, int *losses) {
    int total = countNodes(root);
    if (total == 0) {
        printf(RED "\n   No words in the dictionary!\n" RESET);
        pauseScreen();
        return;
    }

    /* Pick a random word from the BST */
    int k = rand() % total;
    struct Node *chosen = getKthWord(root, &k);
    char *word = chosen->word;
    int len = strlen(word);

    char shown[MAX_WORD];         /* word with blanks, e.g. T _ G _ R */
    char tried[27] = "";          /* letters already guessed */
    char message[80] = "";
    int wrong = 0, found = 0, i;
    char ch;

    for (i = 0; i < len; i++)
        shown[i] = '_';
    shown[len] = '\0';

    while (wrong < MAX_LIVES && found < len) {
        clearScreen();
        printTitle();
        drawHangman(wrong);

        printf(CYAN "   Hint          : %s\n" RESET, chosen->hint);
        printf("   Word          : ");
        for (i = 0; i < len; i++)
            printf("%c ", shown[i]);
        printf("  (%d letters)\n", len);
        printf("   Letters tried : %s\n", tried);
        printf("   Lives left    : " RED);
        for (i = 0; i < MAX_LIVES - wrong; i++)
            printf("<3 ");
        printf(RESET "\n\n");

        if (message[0] != '\0')
            printf("   %s\n\n", message);

        printf("   Guess a letter: ");
        if (scanf(" %c", &ch) != 1)
            break;
        ch = toupper(ch);

        if (!isalpha(ch)) {
            strcpy(message, RED "Please enter a letter (A-Z) only." RESET);
            continue;
        }
        if (strchr(tried, ch) != NULL) {
            sprintf(message, YELLOW "You already tried '%c'." RESET, ch);
            continue;
        }

        /* Add letter to tried list */
        int t = strlen(tried);
        tried[t] = ch;
        tried[t + 1] = '\0';

        /* Check the letter in the word */
        int hit = 0;
        for (i = 0; i < len; i++) {
            if (word[i] == ch) {
                shown[i] = ch;
                found++;
                hit = 1;
            }
        }

        if (hit)
            sprintf(message, GREEN "Yes! '%c' is in the word." RESET, ch);
        else {
            wrong++;
            sprintf(message, RED "Sorry, '%c' is not in the word." RESET, ch);
        }
    }

    /* Final result screen */
    clearScreen();
    printTitle();
    drawHangman(wrong);
    if (found == len) {
        (*wins)++;
        printf(GREEN "   *** CONGRATULATIONS! YOU WON! ***\n" RESET);
    } else {
        (*losses)++;
        printf(RED "   *** GAME OVER! The man is hanged. ***\n" RESET);
    }
    printf("   The word was : " CYAN "%s\n" RESET, word);
    printf("   Score        : Wins = %d | Losses = %d\n", *wins, *losses);
    pauseScreen();
}

/* ---------- Add a new word given by the user ---------- */
struct Node* addWord(struct Node *root) {
    char word[MAX_WORD], hint[MAX_HINT];
    int i;

    printf("\n   Enter new word (letters only): ");
    scanf("%29s", word);

    for (i = 0; word[i] != '\0'; i++) {
        if (!isalpha(word[i])) {
            printf(RED "   Invalid word! Use letters only.\n" RESET);
            pauseScreen();
            return root;
        }
        word[i] = toupper(word[i]);
    }

    if (search(root, word) != NULL) {
        printf(YELLOW "   '%s' is already in the dictionary.\n" RESET, word);
        pauseScreen();
        return root;
    }

    printf("   Enter a hint for the word     : ");
    scanf(" %59[^\n]", hint);

    root = insert(root, word, hint);
    printf(GREEN "   '%s' added to the BST successfully!\n" RESET, word);
    pauseScreen();
    return root;
}

/* ---------- Search a word given by the user ---------- */
void searchWord(struct Node *root) {
    char word[MAX_WORD];
    int i;

    printf("\n   Enter word to search: ");
    scanf("%29s", word);
    for (i = 0; word[i] != '\0'; i++)
        word[i] = toupper(word[i]);

    struct Node *result = search(root, word);
    if (result != NULL)
        printf(GREEN "   Found! %s  ->  Hint: %s\n" RESET, result->word, result->hint);
    else
        printf(RED "   '%s' is not in the dictionary.\n" RESET, word);
    pauseScreen();
}

/* ---------- Load starting words into the BST ---------- */
struct Node* loadWords(struct Node *root) {
    root = insert(root, "MANGO",      "King of fruits");
    root = insert(root, "ELEPHANT",   "Largest land animal");
    root = insert(root, "TIGER",      "National animal of India");
    root = insert(root, "CRICKET",    "Most loved sport in India");
    root = insert(root, "POINTER",    "Stores the address of a variable in C");
    root = insert(root, "STACK",      "Data structure that follows LIFO");
    root = insert(root, "QUEUE",      "Data structure that follows FIFO");
    root = insert(root, "BENGALURU",  "Silicon Valley of India");
    root = insert(root, "KEYBOARD",   "Input device with many keys");
    root = insert(root, "RAINBOW",    "Seven colours in the sky");
    root = insert(root, "LOTUS",      "National flower of India");
    root = insert(root, "PEACOCK",    "National bird of India");
    root = insert(root, "ALGORITHM",  "Step-by-step method to solve a problem");
    root = insert(root, "GUITAR",     "Musical instrument with six strings");
    root = insert(root, "VOLCANO",    "Mountain that throws out lava");
    return root;
}

/* ========================== MAIN ============================ */

int main() {
    struct Node *root = NULL;
    int choice, wins = 0, losses = 0, count;

    srand(time(NULL));
    root = loadWords(root);

    while (1) {
        clearScreen();
        printTitle();
        printf("\n");
        printf("   +----------------------------------+\n");
        printf("   |  1. Play Game                    |\n");
        printf("   |  2. Add New Word                 |\n");
        printf("   |  3. View All Words (A to Z)      |\n");
        printf("   |  4. Search a Word                |\n");
        printf("   |  5. Exit                         |\n");
        printf("   +----------------------------------+\n");
        printf("   Words in dictionary : %d\n", countNodes(root));
        printf("   Enter your choice   : ");

        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');   /* clear wrong input */
            continue;
        }

        switch (choice) {
            case 1:
                playGame(root, &wins, &losses);
                break;
            case 2:
                root = addWord(root);
                break;
            case 3:
                count = 0;
                printf(CYAN "\n   Dictionary (Inorder traversal of BST):\n\n" RESET);
                displayWords(root, &count);
                pauseScreen();
                break;
            case 4:
                searchWord(root);
                break;
            case 5:
                freeTree(root);
                printf(GREEN "\n   Thanks for playing! Final score: Wins = %d | Losses = %d\n\n" RESET,
                       wins, losses);
                return 0;
            default:
                printf(RED "   Invalid choice! Try again.\n" RESET);
                pauseScreen();
        }
    }
}
