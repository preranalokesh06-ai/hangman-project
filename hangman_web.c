/*
 * ============================================================
 *   HANGMAN WORD GAME  -  WEB VERSION (Front end + Back end)
 * ============================================================
 *  Back end  : this C program. It keeps the words in the
 *              Binary Search Tree from hangman.c and runs a
 *              small web server on port 8080.
 *  Front end : index.html (HTML + CSS + JavaScript). It shows
 *              the game in the browser and talks to this
 *              C program.
 *
 *  Keep hangman.c, hangman_web.c and index.html in the SAME
 *  folder. Works on Linux / GitHub Codespaces.
 *  Build :  gcc hangman_web.c -o hangman_web
 *  Run   :  ./hangman_web      then open http://localhost:8080
 * ============================================================
 */

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <signal.h>

/* Reuse all the BST code from hangman.c.
   Its main() is renamed so that this file can have its own main(). */
#define main console_main
#include "hangman.c"
#undef main

#define PORT 8080
#define BODY_SIZE 65536

/* ---------------- Game data (global) ---------------- */
struct Node *treeRoot = NULL;       /* root of the BST          */
struct Node *chosenWord = NULL;     /* word being guessed       */
char shownWord[MAX_WORD];           /* e.g. T_G_R               */
char triedLetters[27];              /* letters already guessed  */
int wrongCount = 0, foundCount = 0, wordLength = 0;
int totalWins = 0, totalLosses = 0;

/* ================= SMALL HELPER FUNCTIONS ================= */

/* Turns "Earth%20natural+satellite" into "Earth natural satellite" */
void urlDecode(char *dst, const char *src, int max) {
    int i = 0;
    while (*src != '\0' && i < max - 1) {
        if (*src == '%' && isxdigit((unsigned char) src[1]) && isxdigit((unsigned char) src[2])) {
            char hex[3] = {src[1], src[2], '\0'};
            dst[i++] = (char) strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            dst[i++] = ' ';
            src++;
        } else {
            dst[i++] = *src++;
        }
    }
    dst[i] = '\0';
}

/* Reads one value from a query like "w=TIGER&h=Big+cat" */
int getParam(const char *query, const char *name, char *out, int max) {
    char raw[512];
    int nameLen = strlen(name);
    const char *p = query;

    while (*p != '\0') {
        if (strncmp(p, name, nameLen) == 0 && p[nameLen] == '=') {
            int i = 0;
            p += nameLen + 1;
            while (*p != '\0' && *p != '&' && i < (int) sizeof(raw) - 1)
                raw[i++] = *p++;
            raw[i] = '\0';
            urlDecode(out, raw, max);
            return 1;
        }
        p = strchr(p, '&');           /* jump to the next parameter */
        if (p == NULL) break;
        p++;
    }
    out[0] = '\0';
    return 0;
}

/* Makes text safe to put inside JSON quotes */
void jsonEscape(char *dst, const char *src, int max) {
    int i = 0;
    while (*src != '\0' && i < max - 3) {
        if (*src == '"' || *src == '\\')
            dst[i++] = '\\';
        if ((unsigned char) *src >= 32)
            dst[i++] = *src;
        src++;
    }
    dst[i] = '\0';
}

/* ================= GAME LOGIC (uses the BST) ================= */

void startNewGame() {
    int i, total = countNodes(treeRoot);
    if (total == 0)
        return;

    int k = rand() % total;                      /* random position */
    chosenWord = getKthWord(treeRoot, &k);       /* BST inorder     */
    wordLength = strlen(chosenWord->word);

    for (i = 0; i < wordLength; i++)
        shownWord[i] = '_';
    shownWord[wordLength] = '\0';
    triedLetters[0] = '\0';
    wrongCount = 0;
    foundCount = 0;
}

int gameIsOver() {
    return foundCount == wordLength || wrongCount >= MAX_LIVES;
}

void guessLetter(char ch) {
    int i, hit = 0;
    if (chosenWord == NULL || gameIsOver() || !isalpha((unsigned char) ch))
        return;
    ch = toupper((unsigned char) ch);
    if (strchr(triedLetters, ch) != NULL)
        return;                                  /* already tried */

    int t = strlen(triedLetters);
    triedLetters[t] = ch;
    triedLetters[t + 1] = '\0';

    for (i = 0; i < wordLength; i++) {
        if (chosenWord->word[i] == ch) {
            shownWord[i] = ch;
            foundCount++;
            hit = 1;
        }
    }
    if (!hit)
        wrongCount++;

    if (foundCount == wordLength) totalWins++;
    else if (wrongCount >= MAX_LIVES) totalLosses++;
}

/* Current game as JSON, for the front end */
void gameStateJson(char *body) {
    char hint[2 * MAX_HINT];
    const char *status = "playing";

    if (chosenWord == NULL) {
        strcpy(body, "{\"status\":\"none\"}");
        return;
    }
    if (foundCount == wordLength) status = "won";
    else if (wrongCount >= MAX_LIVES) status = "lost";

    jsonEscape(hint, chosenWord->hint, sizeof(hint));
    sprintf(body,
            "{\"hint\":\"%s\",\"shown\":\"%s\",\"tried\":\"%s\",\"wrong\":%d,"
            "\"maxLives\":%d,\"status\":\"%s\",\"word\":\"%s\",\"wins\":%d,\"losses\":%d}",
            hint, shownWord, triedLetters, wrongCount, MAX_LIVES, status,
            gameIsOver() ? chosenWord->word : "", totalWins, totalLosses);
}

/* Inorder traversal: writes all words A to Z into a JSON list */
void wordsJson(struct Node *root, char *body, int *first) {
    char hint[2 * MAX_HINT], item[200];
    if (root == NULL)
        return;
    wordsJson(root->left, body, first);

    jsonEscape(hint, root->hint, sizeof(hint));
    sprintf(item, "%s{\"word\":\"%s\",\"hint\":\"%s\"}", *first ? "" : ",", root->word, hint);
    if (strlen(body) + strlen(item) < BODY_SIZE - 10)
        strcat(body, item);
    *first = 0;

    wordsJson(root->right, body, first);
}

void searchJson(const char *query, char *body) {
    char word[MAX_WORD], hint[2 * MAX_HINT];
    int i;
    getParam(query, "w", word, MAX_WORD);
    for (i = 0; word[i] != '\0'; i++)
        word[i] = toupper((unsigned char) word[i]);

    struct Node *result = search(treeRoot, word);          /* BST search */
    if (result != NULL) {
        jsonEscape(hint, result->hint, sizeof(hint));
        sprintf(body, "{\"found\":true,\"word\":\"%s\",\"hint\":\"%s\"}", result->word, hint);
    } else {
        strcpy(body, "{\"found\":false}");
    }
}

void addJson(const char *query, char *body) {
    char word[MAX_WORD], hint[MAX_HINT];
    int i;
    getParam(query, "w", word, MAX_WORD);
    getParam(query, "h", hint, MAX_HINT);

    if (word[0] == '\0' || hint[0] == '\0') {
        strcpy(body, "{\"ok\":false,\"message\":\"Please enter both the word and the hint.\"}");
        return;
    }
    for (i = 0; word[i] != '\0'; i++) {
        if (!isalpha((unsigned char) word[i])) {
            strcpy(body, "{\"ok\":false,\"message\":\"Invalid word! Use letters only.\"}");
            return;
        }
        word[i] = toupper((unsigned char) word[i]);
    }
    if (search(treeRoot, word) != NULL) {                  /* BST search */
        sprintf(body, "{\"ok\":false,\"message\":\"%s is already in the dictionary.\"}", word);
        return;
    }
    treeRoot = insert(treeRoot, word, hint);               /* BST insert */
    sprintf(body, "{\"ok\":true,\"message\":\"%s added to the BST successfully!\"}", word);
}

/* ================= WEB SERVER PART ================= */

void sendAll(int client, const char *data, long length) {
    while (length > 0) {
        long sent = send(client, data, length, 0);
        if (sent <= 0) return;
        data += sent;
        length -= sent;
    }
}

void sendResponse(int client, const char *status, const char *type,
                  const char *body, long length) {
    char header[256];
    sprintf(header, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %ld\r\n"
                    "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
            status, type, length);
    sendAll(client, header, strlen(header));
    sendAll(client, body, length);
}

/* Sends the front end page (index.html) to the browser */
void sendPage(int client) {
    FILE *fp = fopen("index.html", "rb");
    if (fp == NULL) {
        const char *msg = "index.html not found. Keep it in the same folder as hangman_web.";
        sendResponse(client, "404 Not Found", "text/plain", msg, strlen(msg));
        return;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *page = (char *) malloc(size);
    if (page != NULL && fread(page, 1, size, fp) == (size_t) size)
        sendResponse(client, "200 OK", "text/html; charset=utf-8", page, size);
    free(page);
    fclose(fp);
}

/* Reads one request from the browser and answers it */
void handleRequest(int client) {
    static char body[BODY_SIZE];
    char request[4096], path[2048];
    char *query;
    int first = 1;

    int n = recv(client, request, sizeof(request) - 1, 0);
    if (n <= 0) return;
    request[n] = '\0';
    if (sscanf(request, "%*s %2047s", path) != 1) return;

    query = strchr(path, '?');           /* split "/api/guess?l=A" */
    if (query != NULL) *query++ = '\0';
    else query = "";

    if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
        sendPage(client);
        return;
    }

    if (strcmp(path, "/api/new") == 0) {
        startNewGame();
        gameStateJson(body);
    } else if (strcmp(path, "/api/guess") == 0) {
        char letter[4];
        getParam(query, "l", letter, sizeof(letter));
        guessLetter(letter[0]);
        gameStateJson(body);
    } else if (strcmp(path, "/api/words") == 0) {
        strcpy(body, "[");
        wordsJson(treeRoot, body, &first);
        strcat(body, "]");
    } else if (strcmp(path, "/api/search") == 0) {
        searchJson(query, body);
    } else if (strcmp(path, "/api/add") == 0) {
        addJson(query, body);
    } else if (strcmp(path, "/api/stats") == 0) {
        sprintf(body, "{\"count\":%d,\"wins\":%d,\"losses\":%d}",
                countNodes(treeRoot), totalWins, totalLosses);
    } else {
        const char *msg = "Page not found";
        sendResponse(client, "404 Not Found", "text/plain", msg, strlen(msg));
        return;
    }
    sendResponse(client, "200 OK", "application/json", body, strlen(body));
}

/* ========================== MAIN ============================ */

int main() {
    struct sockaddr_in address;
    int server, option = 1;

    signal(SIGPIPE, SIG_IGN);
    srand(time(NULL));
    treeRoot = loadWords(treeRoot);          /* load 15 words into the BST */

    server = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server, (struct sockaddr *) &address, sizeof(address)) < 0) {
        printf(RED "Port %d is busy. Close the old server and try again.\n" RESET, PORT);
        return 1;
    }
    listen(server, 10);

    printf(GREEN "==============================================\n");
    printf("  Hangman back end is running (BST in C)\n");
    printf("  Open http://localhost:%d in your browser\n", PORT);
    printf("  Press Ctrl + C to stop the server\n");
    printf("==============================================\n" RESET);
    fflush(stdout);

    while (1) {
        int client = accept(server, NULL, NULL);
        if (client < 0) continue;
        handleRequest(client);
        close(client);
    }
}
