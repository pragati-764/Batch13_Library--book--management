#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_BOOKS 50
#define LOAN_DAYS 14
#define FINE_PER_DAY 5

#define ID_NAME 101
#define ID_SAP 102
#define ID_STUDENT_LOGIN 103
#define ID_ADMIN_LOGIN 104
#define ID_PASSWORD 105
#define ID_ADMIN_SUBMIT 106
#define ID_BACK 107
#define ID_BOOK_ID 201
#define ID_TITLE 202
#define ID_AUTHOR 203
#define ID_ADD 204
#define ID_DELETE 205
#define ID_ISSUE 206
#define ID_RETURN 207
#define ID_SHOW_ALL 208
#define ID_MY_BOOKS 209
#define ID_LOGOUT 210
#define ID_SEARCH_ID 211
#define ID_SEARCH 212
#define ID_SORT_TITLE 213
#define ID_SORT_ID 214
#define ID_LIST 999

struct Book {
    int id;
    char title[50];
    char author[50];
    int issued;
    int studentSap;
    char studentName[50];
    time_t dueDate;
};

struct Book books[MAX_BOOKS];
int bookCount = 0;
int currentSap = 0;
char currentUser[50] = "";
int currentAdmin = 0;

HWND mainWindow;
HFONT fontTitle, fontSubTitle, fontNormal, fontButton, fontSmall, fontMono;
HBRUSH brushBackground, brushWhite, brushHeader, brushEdit;
COLORREF COLOR_BG = RGB(239, 246, 255);
COLORREF COLOR_TEXT = RGB(30, 41, 59);
COLORREF COLOR_MUTED = RGB(71, 85, 105);
COLORREF COLOR_HEADER = RGB(30, 64, 175);

time_t createDueDate(void) {
    time_t now = time(NULL);
    struct tm d = *localtime(&now);
    d.tm_mday += LOAN_DAYS;
    d.tm_hour = 23; d.tm_min = 59; d.tm_sec = 59;
    return mktime(&d);
}

int calculateFine(time_t dueDate) {
    time_t now = time(NULL);
    double secondsLate = difftime(now, dueDate);
    int lateDays;
    if (dueDate == 0 || secondsLate <= 0) return 0;
    lateDays = (int)(secondsLate / 86400);
    if (secondsLate > lateDays * 86400) lateDays++;
    return lateDays * FINE_PER_DAY;
}

void formatDueDate(time_t dueDate, char *out, int size) {
    struct tm *d;
    if (dueDate == 0) { strncpy(out, "-", size - 1); out[size - 1] = 0; return; }
    d = localtime(&dueDate);
    if (d) strftime(out, size, "%d-%m-%Y", d);
    else { strncpy(out, "-", size - 1); out[size - 1] = 0; }
}

void saveBooks(void) {
    FILE *fp = fopen("books.dat", "wb");
    if (!fp) return;
    fwrite(&bookCount, sizeof(bookCount), 1, fp);
    fwrite(books, sizeof(struct Book), bookCount, fp);
    fclose(fp);
}

void loadBooks(void) {
    FILE *fp = fopen("books.dat", "rb");
    if (!fp) { bookCount = 0; return; }
    if (fread(&bookCount, sizeof(bookCount), 1, fp) != 1 || bookCount < 0 || bookCount > MAX_BOOKS) {
        bookCount = 0; fclose(fp); return;
    }
    if (fread(books, sizeof(struct Book), bookCount, fp) != (size_t)bookCount) bookCount = 0;
    fclose(fp);
}

int issuedCount(int sap) {
    int i, total = 0;
    for (i = 0; i < bookCount; i++)
        if (books[i].issued && books[i].studentSap == sap) total++;
    return total;
}

int availableCount(void) {
    int i, total = 0;
    for (i = 0; i < bookCount; i++) if (!books[i].issued) total++;
    return total;
}

void clearWindow(void) {
    HWND child = GetWindow(mainWindow, GW_CHILD);
    while (child) {
        HWND next = GetWindow(child, GW_HWNDNEXT);
        DestroyWindow(child);
        child = next;
    }
    InvalidateRect(mainWindow, NULL, TRUE);
}

HWND makeLabel(const char *text, int x, int y, int w, int height, HFONT font) {
    HWND ctrl = CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE,
        x, y, w, height, mainWindow, NULL, NULL, NULL);
    SendMessage(ctrl, WM_SETFONT, (WPARAM)font, TRUE);
    return ctrl;
}

HWND makeEdit(int id, int x, int y, int w, int height, int password) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
    HWND ctrl;
    if (password) style |= ES_PASSWORD;
    ctrl = CreateWindowA("EDIT", "", style, x, y, w, height,
        mainWindow, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessage(ctrl, WM_SETFONT, (WPARAM)fontNormal, TRUE);
    return ctrl;
}

HWND makeButton(const char *text, int id, int x, int y, int w, int height) {
    HWND ctrl = CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, w, height, mainWindow, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessage(ctrl, WM_SETFONT, (WPARAM)fontButton, TRUE);
    return ctrl;
}

void getText(int id, char *buf, int size) {
    HWND ctrl = GetDlgItem(mainWindow, id);
    if (!ctrl) { buf[0] = 0; return; }
    GetWindowTextA(ctrl, buf, size);
}

void infoBox(const char *msg) {
    MessageBoxA(mainWindow, msg, "Library Management System", MB_OK | MB_ICONINFORMATION);
}

void errorBox(const char *msg) {
    MessageBoxA(mainWindow, msg, "Library Management System", MB_OK | MB_ICONERROR);
}

void drawPanel(HDC hdc, int left, int top, int right, int bottom, COLORREF color) {
    RECT r;
    HBRUSH b = CreateSolidBrush(color);
    r.left = left; r.top = top; r.right = right; r.bottom = bottom;
    FillRect(hdc, &r, b);
    DeleteObject(b);
}

void showLogin(void) {
    clearWindow();
    currentAdmin = 0;
    SetWindowTextA(mainWindow, "Library Management System");

    makeLabel("LIBRARY MANAGEMENT SYSTEM", 245, 65, 520, 45, fontTitle);
    makeLabel("University Library Portal", 365, 112, 280, 30, fontSubTitle);
    makeLabel("Student Login", 405, 185, 200, 32, fontSubTitle);

    makeLabel("Full Name", 315, 240, 150, 25, fontNormal);
    makeEdit(ID_NAME, 315, 270, 380, 36, 0);

    makeLabel("SAP ID", 315, 325, 150, 25, fontNormal);
    makeEdit(ID_SAP, 315, 355, 380, 36, 0);

    makeButton("STUDENT LOGIN", ID_STUDENT_LOGIN, 315, 425, 380, 44);
    makeLabel("Administrator?", 445, 490, 130, 24, fontSmall);
    makeButton("ADMINISTRATOR LOGIN", ID_ADMIN_LOGIN, 315, 525, 380, 42);

    makeLabel("C Programming | Native Windows GUI | No external GUI library", 315, 610, 430, 25, fontSmall);
}

void showAdminLogin(void) {
    clearWindow();
    makeLabel("ADMINISTRATOR LOGIN", 330, 125, 400, 45, fontTitle);
    makeLabel("Secure access to library management", 350, 175, 360, 28, fontSubTitle);
    makeLabel("Admin Password", 315, 255, 200, 25, fontNormal);
    makeEdit(ID_PASSWORD, 315, 287, 380, 38, 1);
    makeButton("LOGIN AS ADMIN", ID_ADMIN_SUBMIT, 315, 360, 380, 44);
    makeButton("BACK TO LOGIN", ID_BACK, 315, 425, 380, 40);
}

void makeBookListText(char *out, int mode, int searchId) {
    int i, found = 0;
    char line[400], due[30], status[40], fineText[40];
    out[0] = '\0';

    strcat(out, "ID    TITLE                    AUTHOR                 STATUS          DUE DATE     FINE\r\n");
    strcat(out, "------------------------------------------------------------------------------------------------\r\n");

    for (i = 0; i < bookCount; i++) {
        int fine;
        if (mode == 1 && !(books[i].issued && books[i].studentSap == currentSap)) continue;
        if (mode == 2 && books[i].id != searchId) continue;

        if (!books[i].issued) strcpy(status, "Available");
        else if (!currentAdmin && books[i].studentSap == currentSap) strcpy(status, "Issued by YOU");
        else strcpy(status, "Issued");

        formatDueDate(books[i].dueDate, due, sizeof(due));
        fine = books[i].issued ? calculateFine(books[i].dueDate) : 0;
        if (fine > 0) sprintf(fineText, "Rs.%d", fine);
        else strcpy(fineText, "Rs.0");

        sprintf(line, "%-5d %-24.24s %-22.22s %-15.15s %-12s %s\r\n",
            books[i].id, books[i].title, books[i].author, status, due, fineText);
        strcat(out, line);

        if (currentAdmin && books[i].issued) {
            sprintf(line, "      -> Issued to: %-24.24s | SAP: %d\r\n",
                books[i].studentName, books[i].studentSap);
            strcat(out, line);
        }
        found = 1;
    }

    if (!found) strcat(out, "\r\nNo matching books found.\r\n");
}

void showDashboard(int admin) {
    char temp[200];
    HWND list;
    clearWindow();
    currentAdmin = admin;

    if (admin) {
        makeLabel("ADMIN DASHBOARD", 35, 35, 380, 42, fontTitle);
        makeLabel("Manage books, search records and sort the library", 38, 80, 500, 26, fontSubTitle);

        sprintf(temp, "TOTAL BOOKS\n%d", bookCount);
        makeLabel(temp, 38, 125, 170, 55, fontButton);
        sprintf(temp, "AVAILABLE\n%d", availableCount());
        makeLabel(temp, 225, 125, 170, 55, fontButton);
        sprintf(temp, "ISSUED\n%d", bookCount - availableCount());
        makeLabel(temp, 412, 125, 170, 55, fontButton);

        makeLabel("Book ID", 38, 215, 90, 25, fontNormal);
        makeEdit(ID_BOOK_ID, 38, 243, 110, 34, 0);
        makeLabel("Title", 165, 215, 90, 25, fontNormal);
        makeEdit(ID_TITLE, 165, 243, 240, 34, 0);
        makeLabel("Author", 422, 215, 90, 25, fontNormal);
        makeEdit(ID_AUTHOR, 422, 243, 220, 34, 0);
        makeButton("ADD BOOK", ID_ADD, 660, 241, 135, 38);
        makeButton("DELETE", ID_DELETE, 810, 241, 120, 38);
    } else {
        sprintf(temp, "Welcome, %s", currentUser);
        makeLabel(temp, 35, 35, 600, 42, fontTitle);
        sprintf(temp, "SAP ID: %d", currentSap);
        makeLabel(temp, 38, 82, 220, 26, fontSubTitle);

        sprintf(temp, "MY BOOKS\n%d / 3", issuedCount(currentSap));
        makeLabel(temp, 38, 125, 170, 55, fontButton);
        sprintf(temp, "AVAILABLE\n%d", availableCount());
        makeLabel(temp, 225, 125, 170, 55, fontButton);
        sprintf(temp, "LOAN PERIOD\n%d DAYS", LOAN_DAYS);
        makeLabel(temp, 412, 125, 170, 55, fontButton);

        makeLabel("Book ID", 38, 215, 90, 25, fontNormal);
        makeEdit(ID_BOOK_ID, 38, 243, 140, 34, 0);
        makeButton("ISSUE BOOK", ID_ISSUE, 195, 241, 135, 38);
        makeButton("RETURN BOOK", ID_RETURN, 345, 241, 145, 38);
        makeButton("MY BOOKS", ID_MY_BOOKS, 505, 241, 125, 38);
    }

    makeLabel("Search ID", 38, 315, 100, 25, fontNormal);
    makeEdit(ID_SEARCH_ID, 125, 311, 110, 34, 0);
    makeButton("SEARCH", ID_SEARCH, 250, 309, 100, 38);
    makeButton("SHOW ALL", ID_SHOW_ALL, 365, 309, 110, 38);
    makeButton("SORT TITLE", ID_SORT_TITLE, 490, 309, 120, 38);
    makeButton("SORT ID", ID_SORT_ID, 625, 309, 105, 38);
    makeButton("LOGOUT", ID_LOGOUT, 830, 35, 100, 38);

    list = CreateWindowA("EDIT", "",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL |
        ES_AUTOHSCROLL | ES_READONLY | WS_VSCROLL | WS_HSCROLL,
        38, 375, 892, 285, mainWindow, (HMENU)(INT_PTR)ID_LIST, NULL, NULL);
    SendMessage(list, WM_SETFONT, (WPARAM)fontMono, TRUE);

    {
        char output[20000];
        makeBookListText(output, 0, 0);
        SetWindowTextA(list, output);
    }
}

void refreshList(int mode, int searchId) {
    HWND list = GetDlgItem(mainWindow, ID_LIST);
    char output[20000];
    makeBookListText(output, mode, searchId);
    if (list) SetWindowTextA(list, output);
}

void sortBooksGui(int byTitle) {
    int i, j;
    struct Book temp;
    if (bookCount < 2) { infoBox("Not enough books to sort."); return; }

    for (i = 0; i < bookCount - 1; i++) {
        for (j = 0; j < bookCount - i - 1; j++) {
            int swap = 0;
            if (byTitle && strcmp(books[j].title, books[j + 1].title) > 0) swap = 1;
            if (!byTitle && books[j].id > books[j + 1].id) swap = 1;
            if (swap) {
                temp = books[j]; books[j] = books[j + 1]; books[j + 1] = temp;
            }
        }
    }
    saveBooks();
    refreshList(0, 0);
    infoBox(byTitle ? "Books sorted by title." : "Books sorted by Book ID.");
}

void addBookGui(void) {
    char idText[30], title[50], author[50];
    int id, i;
    getText(ID_BOOK_ID, idText, sizeof(idText));
    getText(ID_TITLE, title, sizeof(title));
    getText(ID_AUTHOR, author, sizeof(author));

    if (!idText[0] || !title[0] || !author[0]) {
        errorBox("Please enter Book ID, Title and Author."); return;
    }
    id = atoi(idText);
    if (id <= 0) { errorBox("Enter a valid Book ID."); return; }
    if (bookCount >= MAX_BOOKS) { errorBox("Library is full."); return; }

    for (i = 0; i < bookCount; i++)
        if (books[i].id == id) { errorBox("This Book ID already exists."); return; }

    books[bookCount].id = id;
    strncpy(books[bookCount].title, title, 49); books[bookCount].title[49] = 0;
    strncpy(books[bookCount].author, author, 49); books[bookCount].author[49] = 0;
    books[bookCount].issued = 0;
    books[bookCount].studentSap = 0;
    books[bookCount].studentName[0] = 0;
    books[bookCount].dueDate = 0;
    bookCount++;
    saveBooks();
    infoBox("Book added successfully!");
    showDashboard(1);
}

void deleteBookGui(void) {
    char idText[30];
    int id, i, j;
    getText(ID_BOOK_ID, idText, sizeof(idText));
    id = atoi(idText);
    if (id <= 0) { errorBox("Enter a valid Book ID."); return; }

    for (i = 0; i < bookCount; i++) {
        if (books[i].id == id) {
            if (books[i].issued) { errorBox("Cannot delete a book that is currently issued."); return; }
            for (j = i; j < bookCount - 1; j++) books[j] = books[j + 1];
            bookCount--;
            saveBooks();
            infoBox("Book deleted successfully!");
            showDashboard(1);
            return;
        }
    }
    errorBox("Book not found.");
}

void issueBookGui(void) {
    char idText[30], due[30], message[300];
    int id, i;

    if (issuedCount(currentSap) >= 3) {
        errorBox("Maximum 3-book limit reached.\nReturn a book before issuing another.");
        return;
    }

    getText(ID_BOOK_ID, idText, sizeof(idText));
    id = atoi(idText);
    if (id <= 0) { errorBox("Enter a valid Book ID."); return; }

    for (i = 0; i < bookCount; i++) {
        if (books[i].id == id) {
            if (books[i].issued) { errorBox("This book is already issued."); return; }

            books[i].issued = 1;
            books[i].studentSap = currentSap;
            strncpy(books[i].studentName, currentUser, 49);
            books[i].studentName[49] = 0;
            books[i].dueDate = createDueDate();
            saveBooks();

            formatDueDate(books[i].dueDate, due, sizeof(due));
            sprintf(message,
                "Book issued successfully!\n\nBook: %s\nDue Date: %s\nLoan Period: %d days\nLate Fine: Rs. %d per day",
                books[i].title, due, LOAN_DAYS, FINE_PER_DAY);
            infoBox(message);
            showDashboard(0);
            return;
        }
    }
    errorBox("Book not found.");
}

void returnBookGui(void) {
    char idText[30], due[30], message[350];
    int id, i, fine;

    getText(ID_BOOK_ID, idText, sizeof(idText));
    id = atoi(idText);
    if (id <= 0) { errorBox("Enter a valid Book ID."); return; }

    for (i = 0; i < bookCount; i++) {
        if (books[i].id == id) {
            if (!books[i].issued) { errorBox("This book is not issued."); return; }
            if (books[i].studentSap != currentSap) {
                errorBox("This book was not issued by you."); return;
            }

            fine = calculateFine(books[i].dueDate);
            formatDueDate(books[i].dueDate, due, sizeof(due));

            if (fine > 0)
                sprintf(message,
                    "RETURN SUMMARY\n\nBook: %s\nDue Date: %s\nStatus: OVERDUE\nLate Fine: Rs. %d\nFine Rate: Rs. %d/day",
                    books[i].title, due, fine, FINE_PER_DAY);
            else
                sprintf(message,
                    "RETURN SUMMARY\n\nBook: %s\nDue Date: %s\nReturned on time!\nFine: Rs. 0",
                    books[i].title, due);

            books[i].issued = 0;
            books[i].studentSap = 0;
            books[i].studentName[0] = 0;
            books[i].dueDate = 0;
            saveBooks();

            infoBox(message);
            showDashboard(0);
            return;
        }
    }
    errorBox("Book not found.");
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_COMMAND: {
            int id = LOWORD(wParam);

            if (id == ID_STUDENT_LOGIN) {
                char sapText[30];
                getText(ID_NAME, currentUser, sizeof(currentUser));
                getText(ID_SAP, sapText, sizeof(sapText));
                currentSap = atoi(sapText);

                if (!currentUser[0] || currentSap <= 0)
                    errorBox("Please enter your name and a valid SAP ID.");
                else showDashboard(0);
            }
            else if (id == ID_ADMIN_LOGIN) showAdminLogin();
            else if (id == ID_ADMIN_SUBMIT) {
                char p[60];
                getText(ID_PASSWORD, p, sizeof(p));
                if (strcmp(p, "admin123") == 0) showDashboard(1);
                else errorBox("Wrong admin password.");
            }
            else if (id == ID_BACK || id == ID_LOGOUT) showLogin();
            else if (id == ID_ADD) addBookGui();
            else if (id == ID_DELETE) deleteBookGui();
            else if (id == ID_ISSUE) issueBookGui();
            else if (id == ID_RETURN) returnBookGui();
            else if (id == ID_SHOW_ALL) refreshList(0, 0);
            else if (id == ID_MY_BOOKS) refreshList(1, 0);
            else if (id == ID_SEARCH) {
                char t[30];
                int searchId;
                getText(ID_SEARCH_ID, t, sizeof(t));
                searchId = atoi(t);
                if (searchId <= 0) errorBox("Enter a valid Book ID to search.");
                else refreshList(2, searchId);
            }
            else if (id == ID_SORT_TITLE) sortBooksGui(1);
            else if (id == ID_SORT_ID) sortBooksGui(0);
            return 0;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, COLOR_TEXT);
            return (LRESULT)brushBackground;
        }

        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetBkColor(hdc, RGB(255,255,255));
            SetTextColor(hdc, COLOR_TEXT);
            return (LRESULT)brushEdit;
        }

        case WM_ERASEBKGND: {
            RECT r;
            GetClientRect(hwnd, &r);
            FillRect((HDC)wParam, &r, brushBackground);
            return 1;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT r;
            GetClientRect(hwnd, &r);
            drawPanel(hdc, 0, 0, r.right, 18, COLOR_HEADER);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    WNDCLASSA wc;
    MSG msg;
    (void)hPrev; (void)lpCmd;

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "LibraryAppClassV2";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;

    if (!RegisterClassA(&wc)) return 1;

    fontTitle = CreateFontA(30,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        DEFAULT_PITCH,"Segoe UI");
    fontSubTitle = CreateFontA(18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        DEFAULT_PITCH,"Segoe UI");
    fontNormal = CreateFontA(17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        DEFAULT_PITCH,"Segoe UI");
    fontButton = CreateFontA(17,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        DEFAULT_PITCH,"Segoe UI");
    fontSmall = CreateFontA(15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        DEFAULT_PITCH,"Segoe UI");
    fontMono = CreateFontA(16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
        FIXED_PITCH,"Consolas");

    brushBackground = CreateSolidBrush(COLOR_BG);
    brushWhite = CreateSolidBrush(RGB(255,255,255));
    brushHeader = CreateSolidBrush(COLOR_HEADER);
    brushEdit = CreateSolidBrush(RGB(255,255,255));

    loadBooks();

    mainWindow = CreateWindowExA(
        0, "LibraryAppClassV2", "Library Management System",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 990, 735,
        NULL, NULL, hInst, NULL);

    if (!mainWindow) return 1;

    ShowWindow(mainWindow, nShow);
    UpdateWindow(mainWindow);
    showLogin();

    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    DeleteObject(fontTitle);
    DeleteObject(fontSubTitle);
    DeleteObject(fontNormal);
    DeleteObject(fontButton);
    DeleteObject(fontSmall);
    DeleteObject(fontMono);
    DeleteObject(brushBackground);
    DeleteObject(brushWhite);
    DeleteObject(brushHeader);
    DeleteObject(brushEdit);

    return (int)msg.wParam;
}

   
         
