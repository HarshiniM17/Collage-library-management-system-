/*
 * COLLEGE LIBRARY MANAGEMENT SYSTEM
 * First-year C programming project
 *
 * Features:
 * 1. Add and display books
 * 2. Register and display students
 * 3. Search books
 * 4. Issue and return books
 * 5. Display currently borrowed books and overdue books
 * 6. Calculate overdue fines
 * 7. Display transaction history
 * 8. Save data in binary files
 *
 * Compile (GCC):
 *     gcc library_management.c -o library
 * Run:
 *     ./library
 *
 * On Windows (MinGW):
 *     gcc library_management.c -o library.exe
 *     library.exe
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_BOOKS 200
#define MAX_STUDENTS 200
#define MAX_TRANSACTIONS 1000
#define TITLE_LEN 100
#define NAME_LEN 80
#define DEPT_LEN 50
#define ID_LEN 25
#define LOAN_DAYS 14

/* extern declaration + definition: shared library configuration */
extern int finePerDay;
int finePerDay = 5;

/* Structures required by the project */
typedef struct
{
    int bookId;
    char title[TITLE_LEN];
    char author[NAME_LEN];
    char category[NAME_LEN];
    int totalCopies;
    int availableCopies;

    /* Union stores one of two book-identification formats */
    int idType; /* 1 = ISBN, 2 = accession number */
    union
    {
        char isbn[ID_LEN];
        int accessionNumber;
    } identifier;
} Book;

typedef struct
{
    int studentId;
    char name[NAME_LEN];
    char department[DEPT_LEN];
    char phone[20];
} Student;

typedef struct
{
    int transactionId;
    int bookId;
    int studentId;
    time_t issueDate;
    time_t dueDate;
    time_t returnDate;
    int isReturned; /* 0 = not returned, 1 = returned */
} Transaction;

/* Arrays store the records while the program is running */
Book books[MAX_BOOKS];
Student students[MAX_STUDENTS];
Transaction transactions[MAX_TRANSACTIONS];

int bookCount = 0;
int studentCount = 0;
int transactionCount = 0;

/* static: transaction counter is maintained within this source file */
static int nextTransactionId = 1;

/* File names */
const char BOOK_FILE[] = "books.dat";
const char STUDENT_FILE[] = "students.dat";
const char TRANSACTION_FILE[] = "transactions.dat";

/* Function declarations */
void loadData(void);
void saveData(void);
void addBook(void);
void displayBooks(void);
void searchBook(void);
void registerStudent(void);
void displayStudents(void);
void issueBook(void);
void returnBook(void);
void displayBorrowedBooks(void);
void displayOverdueBooks(void);
void displayTransactions(void);
void displaySummary(void);
void showMenu(void);

int readInt(const char *prompt);
void readText(const char *prompt, char *destination, int size);
int findBookIndex(int bookId);
int findStudentIndex(int studentId);
int findActiveTransaction(int studentId, int bookId);
int calculateFine(time_t dueDate, time_t checkDate);
void printDate(time_t dateValue);
void pauseScreen(void);

/* Read a complete line and convert it to an integer */
int readInt(const char *prompt)
{
    char buffer[100];
    int value;
    char extra;

    while (1)
    {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
            return 0;

        if (sscanf(buffer, " %d %c", &value, &extra) == 1)
            return value;

        printf("Invalid input. Please enter a number.\n");
    }
}

/* Read text including spaces */
void readText(const char *prompt, char *destination, int size)
{
    printf("%s", prompt);

    if (fgets(destination, size, stdin) != NULL)
    {
        destination[strcspn(destination, "\n")] = '\0';
    }
    else
    {
        destination[0] = '\0';
    }
}

/* Find a book using its unique book ID */
int findBookIndex(int bookId)
{
    register int i;

    for (i = 0; i < bookCount; i++)
    {
        if (books[i].bookId == bookId)
            return i;
    }
    return -1;
}

/* Find a student using the student ID */
int findStudentIndex(int studentId)
{
    register int i;

    for (i = 0; i < studentCount; i++)
    {
        if (students[i].studentId == studentId)
            return i;
    }
    return -1;
}

/* Find an unreturned transaction for a particular student and book */
int findActiveTransaction(int studentId, int bookId)
{
    register int i;

    for (i = 0; i < transactionCount; i++)
    {
        if (transactions[i].studentId == studentId &&
            transactions[i].bookId == bookId &&
            transactions[i].isReturned == 0)
            return i;
    }
    return -1;
}

/* Load previously saved records from files */
void loadData(void)
{
    FILE *fp;

    fp = fopen(BOOK_FILE, "rb");
    if (fp != NULL)
    {
        bookCount = (int)fread(books, sizeof(Book), MAX_BOOKS, fp);
        fclose(fp);
    }

    fp = fopen(STUDENT_FILE, "rb");
    if (fp != NULL)
    {
        studentCount = (int)fread(students, sizeof(Student), MAX_STUDENTS, fp);
        fclose(fp);
    }

    fp = fopen(TRANSACTION_FILE, "rb");
    if (fp != NULL)
    {
        transactionCount = (int)fread(transactions, sizeof(Transaction),
                                      MAX_TRANSACTIONS, fp);
        fclose(fp);
    }

    /* Continue transaction numbering after loading old records */
    for (int i = 0; i < transactionCount; i++)
    {
        if (transactions[i].transactionId >= nextTransactionId)
            nextTransactionId = transactions[i].transactionId + 1;
    }
}

/* Save all arrays into binary files */
void saveData(void)
{
    FILE *fp;

    fp = fopen(BOOK_FILE, "wb");
    if (fp != NULL)
    {
        fwrite(books, sizeof(Book), bookCount, fp);
        fclose(fp);
    }
    else
        printf("Warning: Could not save book records.\n");

    fp = fopen(STUDENT_FILE, "wb");
    if (fp != NULL)
    {
        fwrite(students, sizeof(Student), studentCount, fp);
        fclose(fp);
    }
    else
        printf("Warning: Could not save student records.\n");

    fp = fopen(TRANSACTION_FILE, "wb");
    if (fp != NULL)
    {
        fwrite(transactions, sizeof(Transaction), transactionCount, fp);
        fclose(fp);
    }
    else
        printf("Warning: Could not save transaction records.\n");
}

/* Add a new book to the inventory */
void addBook(void)
{
    Book *newBook;

    if (bookCount >= MAX_BOOKS)
    {
        printf("Book storage is full.\n");
        return;
    }

    newBook = &books[bookCount];

    printf("\n--- ADD NEW BOOK ---\n");
    newBook->bookId = readInt("Enter unique Book ID: ");

    if (findBookIndex(newBook->bookId) != -1)
    {
        printf("This Book ID already exists.\n");
        return;
    }

    readText("Enter book title: ", newBook->title, TITLE_LEN);
    readText("Enter author name: ", newBook->author, NAME_LEN);
    readText("Enter category/department: ", newBook->category, NAME_LEN);

    printf("Choose identification type:\n1. ISBN\n2. Accession number\n");
    newBook->idType = readInt("Enter choice: ");

    if (newBook->idType == 1)
    {
        readText("Enter ISBN: ", newBook->identifier.isbn, ID_LEN);
    }
    else
    {
        newBook->idType = 2;
        newBook->identifier.accessionNumber =
            readInt("Enter accession number: ");
    }

    newBook->totalCopies = readInt("Enter total copies: ");
    if (newBook->totalCopies < 1)
    {
        printf("At least one copy is required. Book not added.\n");
        return;
    }

    newBook->availableCopies = newBook->totalCopies;
    bookCount++;

    saveData();
    printf("Book added successfully.\n");
}

/* Display all books and their current availability */
void displayBooks(void)
{
    int i;

    printf("\n================ BOOK INVENTORY ================\n");
    if (bookCount == 0)
    {
        printf("No books are registered.\n");
        return;
    }

    printf("%-7s %-25s %-18s %-10s %-8s %-8s\n",
           "ID", "TITLE", "AUTHOR", "CATEGORY", "TOTAL", "AVAILABLE");

    for (i = 0; i < bookCount; i++)
    {
        printf("%-7d %-25.25s %-18.18s %-10.10s %-8d %-8d\n",
               books[i].bookId, books[i].title, books[i].author,
               books[i].category, books[i].totalCopies,
               books[i].availableCopies);
    }
}

/* Search by Book ID or title */
void searchBook(void)
{
    int choice, id, found = 0;
    char keyword[TITLE_LEN];
    int i;

    printf("\n1. Search by Book ID\n2. Search by title\n");
    choice = readInt("Choose search type: ");

    if (choice == 1)
    {
        id = readInt("Enter Book ID: ");
        i = findBookIndex(id);

        if (i != -1)
        {
            printf("\nBook: %s | Author: %s | Available: %d of %d\n",
                   books[i].title, books[i].author,
                   books[i].availableCopies, books[i].totalCopies);
        }
        else
            printf("Book not found.\n");
    }
    else if (choice == 2)
    {
        readText("Enter title or part of title: ", keyword, TITLE_LEN);

        for (i = 0; i < bookCount; i++)
        {
            if (strstr(books[i].title, keyword) != NULL)
            {
                printf("ID: %d | %s | Author: %s | Available: %d\n",
                       books[i].bookId, books[i].title,
                       books[i].author, books[i].availableCopies);
                found = 1;
            }
        }

        if (!found)
            printf("No matching book found.\n");
    }
    else
        printf("Invalid search choice.\n");
}

/* Register a new student */
void registerStudent(void)
{
    Student *newStudent;
    int id;

    if (studentCount >= MAX_STUDENTS)
    {
        printf("Student storage is full.\n");
        return;
    }

    printf("\n--- STUDENT REGISTRATION ---\n");
    id = readInt("Enter student ID: ");

    if (findStudentIndex(id) != -1)
    {
        printf("Student ID already exists.\n");
        return;
    }

    newStudent = &students[studentCount];
    newStudent->studentId = id;

    readText("Enter student name: ", newStudent->name, NAME_LEN);
    readText("Enter department: ", newStudent->department, DEPT_LEN);
    readText("Enter phone number: ", newStudent->phone, 20);

    studentCount++;
    saveData();
    printf("Student registered successfully.\n");
}

/* Display registered students */
void displayStudents(void)
{
    int i;

    printf("\n================ STUDENT RECORDS ================\n");
    if (studentCount == 0)
    {
        printf("No students are registered.\n");
        return;
    }

    printf("%-10s %-25s %-15s %-15s\n",
           "ID", "NAME", "DEPARTMENT", "PHONE");

    for (i = 0; i < studentCount; i++)
    {
        printf("%-10d %-25.25s %-15.15s %-15s\n",
               students[i].studentId, students[i].name,
               students[i].department, students[i].phone);
    }
}

/* Issue a book to a registered student */
void issueBook(void)
{
    int bookId, studentId;
    int b, s;
    Transaction *newTransaction;

    if (transactionCount >= MAX_TRANSACTIONS)
    {
        printf("Transaction storage is full.\n");
        return;
    }

    printf("\n--- ISSUE BOOK ---\n");
    bookId = readInt("Enter Book ID: ");
    studentId = readInt("Enter Student ID: ");

    b = findBookIndex(bookId);
    s = findStudentIndex(studentId);

    if (b == -1)
    {
        printf("Book ID not found.\n");
        return;
    }

    if (s == -1)
    {
        printf("Student is not registered.\n");
        return;
    }

    if (books[b].availableCopies <= 0)
    {
        printf("This book is currently unavailable.\n");
        return;
    }

    if (findActiveTransaction(studentId, bookId) != -1)
    {
        printf("This student already has this book issued.\n");
        return;
    }

    newTransaction = &transactions[transactionCount];
    newTransaction->transactionId = nextTransactionId++;
    newTransaction->bookId = bookId;
    newTransaction->studentId = studentId;
    newTransaction->issueDate = time(NULL);
    newTransaction->dueDate =
        newTransaction->issueDate + (LOAN_DAYS * 24 * 60 * 60);
    newTransaction->returnDate = 0;
    newTransaction->isReturned = 0;

    transactionCount++;
    books[b].availableCopies--;

    saveData();

    printf("Book issued successfully.\n");
    printf("Issue date: ");
    printDate(newTransaction->issueDate);
    printf("Due date: ");
    printDate(newTransaction->dueDate);
}

/* Return an issued book and calculate any overdue fine */
void returnBook(void)
{
    int studentId, bookId;
    int t, b;
    time_t today = time(NULL);
    int fine;

    printf("\n--- RETURN BOOK ---\n");
    studentId = readInt("Enter Student ID: ");
    bookId = readInt("Enter Book ID: ");

    t = findActiveTransaction(studentId, bookId);

    if (t == -1)
    {
        printf("No active issue record found for these details.\n");
        return;
    }

    b = findBookIndex(bookId);
    transactions[t].returnDate = today;
    transactions[t].isReturned = 1;

    if (b != -1 && books[b].availableCopies < books[b].totalCopies)
        books[b].availableCopies++;

    fine = calculateFine(transactions[t].dueDate, today);

    saveData();

    printf("Book returned successfully.\n");
    printf("Return date: ");
    printDate(today);
    printf("Fine amount: Rs. %d\n", fine);
}

/* Calculate overdue fine: Rs. finePerDay for each late day */
int calculateFine(time_t dueDate, time_t checkDate)
{
    double secondsLate;
    auto int overdueDays = 0;

    if (checkDate <= dueDate)
        return 0;

    secondsLate = difftime(checkDate, dueDate);
    overdueDays = (int)(secondsLate / (24 * 60 * 60));

    if (secondsLate > overdueDays * 24.0 * 60.0 * 60.0)
        overdueDays++;

    return overdueDays * finePerDay;
}

/* Print a date in readable format */
void printDate(time_t dateValue)
{
    struct tm *dateInfo = localtime(&dateValue);

    if (dateInfo != NULL)
        printf("%02d-%02d-%04d\n", dateInfo->tm_mday,
               dateInfo->tm_mon + 1, dateInfo->tm_year + 1900);
    else
        printf("Date unavailable\n");
}

/* Display all books that are currently with students */
void displayBorrowedBooks(void)
{
    int i, s, b, count = 0;

    printf("\n================ CURRENTLY BORROWED BOOKS ================\n");

    for (i = 0; i < transactionCount; i++)
    {
        if (transactions[i].isReturned == 0)
        {
            s = findStudentIndex(transactions[i].studentId);
            b = findBookIndex(transactions[i].bookId);

            if (s != -1 && b != -1)
            {
                printf("\nTransaction ID: %d\n",
                       transactions[i].transactionId);
                printf("Student: %s (ID: %d)\n",
                       students[s].name, students[s].studentId);
                printf("Book: %s (ID: %d)\n",
                       books[b].title, books[b].bookId);
                printf("Issue date: ");
                printDate(transactions[i].issueDate);
                printf("Due date: ");
                printDate(transactions[i].dueDate);
                count++;
            }
        }
    }

    if (count == 0)
        printf("No books are currently borrowed.\n");
}

/* Display books not returned by their due date */
void displayOverdueBooks(void)
{
    int i, s, b, fine, count = 0;
    time_t today = time(NULL);

    printf("\n================ OVERDUE BOOKS ================\n");

    for (i = 0; i < transactionCount; i++)
    {
        if (transactions[i].isReturned == 0 &&
            today > transactions[i].dueDate)
        {
            s = findStudentIndex(transactions[i].studentId);
            b = findBookIndex(transactions[i].bookId);
            fine = calculateFine(transactions[i].dueDate, today);

            if (s != -1 && b != -1)
            {
                printf("\nStudent: %s | Student ID: %d\n",
                       students[s].name, students[s].studentId);
                printf("Book: %s | Book ID: %d\n",
                       books[b].title, books[b].bookId);
                printf("Due date: ");
                printDate(transactions[i].dueDate);
                printf("Current overdue fine: Rs. %d\n", fine);
                count++;
            }
        }
    }

    if (count == 0)
        printf("There are no overdue books.\n");
}

/* Display complete issue/return history */
void displayTransactions(void)
{
    int i;

    printf("\n================ TRANSACTION HISTORY ================\n");

    if (transactionCount == 0)
    {
        printf("No transactions recorded.\n");
        return;
    }

    for (i = 0; i < transactionCount; i++)
    {
        printf("\nTransaction ID: %d\n", transactions[i].transactionId);
        printf("Student ID: %d | Book ID: %d\n",
               transactions[i].studentId, transactions[i].bookId);
        printf("Issue date: ");
        printDate(transactions[i].issueDate);
        printf("Due date: ");
        printDate(transactions[i].dueDate);

        if (transactions[i].isReturned)
        {
            printf("Status: RETURNED\nReturn date: ");
            printDate(transactions[i].returnDate);
        }
        else
            printf("Status: NOT RETURNED\n");
    }
}

/* Display a quick overview of the library */
void displaySummary(void)
{
    int i, totalCopies = 0, availableCopies = 0;
    int activeIssues = 0, overdue = 0;
    time_t today = time(NULL);

    for (i = 0; i < bookCount; i++)
    {
        totalCopies += books[i].totalCopies;
        availableCopies += books[i].availableCopies;
    }

    for (i = 0; i < transactionCount; i++)
    {
        if (transactions[i].isReturned == 0)
        {
            activeIssues++;
            if (today > transactions[i].dueDate)
                overdue++;
        }
    }

    printf("\n=============== LIBRARY SUMMARY ===============\n");
    printf("Different book titles : %d\n", bookCount);
    printf("Total book copies     : %d\n", totalCopies);
    printf("Available copies      : %d\n", availableCopies);
    printf("Registered students   : %d\n", studentCount);
    printf("Books currently issued: %d\n", activeIssues);
    printf("Overdue books         : %d\n", overdue);
    printf("Fine per late day     : Rs. %d\n", finePerDay);
}

/* Display the main menu */
void showMenu(void)
{
    printf("\n\n============================================\n");
    printf("       COLLEGE LIBRARY MANAGEMENT SYSTEM\n");
    printf("============================================\n");
    printf("1.  Add a new book\n");
    printf("2.  Display all books\n");
    printf("3.  Search for a book\n");
    printf("4.  Register a student\n");
    printf("5.  Display all students\n");
    printf("6.  Issue a book\n");
    printf("7.  Return a book\n");
    printf("8.  Display currently borrowed books\n");
    printf("9.  Display overdue books and fines\n");
    printf("10. Display transaction history\n");
    printf("11. Display library summary\n");
    printf("0.  Save and exit\n");
    printf("============================================\n");
}

/* Main function: controls the complete application */
int main(void)
{
    int choice;

    loadData();

    printf("Welcome to the College Library Management System!\n");
    printf("Loaded %d books, %d students and %d transactions.\n",
           bookCount, studentCount, transactionCount);

    do
    {
        showMenu();
        choice = readInt("Enter your choice: ");

        switch (choice)
        {
            case 1: addBook(); break;
            case 2: displayBooks(); break;
            case 3: searchBook(); break;
            case 4: registerStudent(); break;
            case 5: displayStudents(); break;
            case 6: issueBook(); break;
            case 7: returnBook(); break;
            case 8: displayBorrowedBooks(); break;
            case 9: displayOverdueBooks(); break;
            case 10: displayTransactions(); break;
            case 11: displaySummary(); break;
            case 0:
                saveData();
                printf("All records saved. Thank you!\n");
                break;
            default:
                printf("Invalid choice. Please select from the menu.\n");
        }

    } while (choice != 0);

    return 0;
}
