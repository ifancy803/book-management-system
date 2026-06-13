#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include<windows.h>

// 图书结构体定义
struct bookdata {
    char type[20];     // 图书类别
    int num;           // 图书编号
    char Name[50];     // 书名
    char author[50];   // 作者
    float price;       // 价格
    int lendnum;       // 已借出数量
    int nolend;        // 未借出数量
    struct bookdata *next;
};

typedef struct bookdata Book;

// ===================== 函数声明 =====================
Book* createBook();                  // 创建一本图书
void addBook(Book** head);           // 添加图书
void printBookList(Book* head);      // 打印所有图书
int writeBookToFile(Book* head, const char* filename);    // 写入二进制文件
Book* readBookFromFile(const char* filename);             // 读取二进制文件
void freeBookList(Book** head);      // 释放链表内存
void showMenu();                     // 显示菜单

// ===================== 主函数 =====================
int main() {
    Book* head = NULL;
    int choice;
	//------------------------------------- 
	//程序开始，自动读取文件数据到链表中 
	//------------------------------------- 
    while (1) {
        showMenu();
        scanf("%d", &choice);
        getchar(); // 吸收回车

        switch (choice) {
            case 1:
                addBook(&head);
                break;
            case 2:
                printBookList(head);
                break;
            case 3:
                writeBookToFile(head, "book.dat");
                break;
            case 4:
                freeBookList(&head);  // 先清空原有链表
                head = readBookFromFile("book.dat");
                break;
            case 0:
                freeBookList(&head);
                printf("程序退出，内存已释放！\n");
                return 0;
            default:
                printf("输入错误，请重新选择！\n");
        }
    }
    //------------------------------------- 
    //结束时，自动把所有文件重新写入文件中 
    //------------------------------------- 
    return 0; 
}

// ===================== 菜单 =====================
void showMenu() {
    printf("\n========== 图书管理系统 ==========\n");
    printf("1. 添加图书\n");
    printf("2. 显示所有图书\n");
    printf("3. 保存图书到二进制文件\n");
    printf("4. 从二进制文件加载图书\n");
    printf("0. 退出程序\n");
    printf("==================================\n");
    printf("请输入操作：");
}

// ===================== 创建图书 =====================
Book* createBook() {
    Book* newNode = (Book*)malloc(sizeof(Book));
    if (newNode == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }
    newNode->next = NULL;

    printf("请输入图书类别：");
    gets(newNode->type);
    printf("请输入图书编号：");
    scanf("%d", &newNode->num);
    getchar();
    printf("请输入书名：");
    gets(newNode->Name);
    printf("请输入作者：");
    gets(newNode->author);
    printf("请输入价格：");
    scanf("%f", &newNode->price);
    printf("请输入已借出数量：");
    scanf("%d", &newNode->lendnum);
    printf("请输入未借出数量：");
    scanf("%d", &newNode->nolend);
    getchar();

    return newNode;
}

// ===================== 添加图书到链表 =====================
void addBook(Book** head) {
    Book* newNode = createBook();
    if (newNode == NULL) return;

    if (*head == NULL) {
        *head = newNode;
    } else {
        Book* p = *head;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = newNode;
    }
    printf("图书添加成功！\n");
}

// ===================== 打印图书链表 =====================
void printBookList(Book* head) {
    if (head == NULL) {
        printf("暂无图书数据！\n");
        return;
    }

    Book* p = head;
    int i = 1;
    system("cls"); //清楚之前的输出 windows.h 
    printf("\n%-8s%6s%10s%10s%8s%8s%8s\n", "类别","编号","书名","作者","价格","已借出","未借出");
    printf("-----------------------------------------------------------\n");
    while (p != NULL) {
        
        printf("%-8s", p->type);
        printf("%6d", p->num);
        printf("%10s", p->Name);
        printf("%10s", p->author);
        printf("  %4.2f", p->price);
        printf("%8d", p->lendnum);
        printf("%8d\n", p->nolend);
        p = p->next;
    }
}

// ===================== 写入二进制文件 =====================
int writeBookToFile(Book* head, const char* filename) {
    FILE* fp = fopen(filename, "wb");
    if (fp == NULL) {
        printf("文件打开失败！\n");
        return 0;
    }

    Book* p = head;
    while (p != NULL) {
        // 不写入链表指针，只写入有效数据
        fwrite(p, sizeof(Book) - sizeof(Book*), 1, fp);
        p = p->next;
    }

    fclose(fp);
    printf("所有图书已成功保存到二进制文件：%s\n", filename);
    return 1;
}

// ===================== 从二进制文件读取 =====================
Book* readBookFromFile(const char* filename) {
    FILE* fp = fopen(filename, "rb");
    if (fp == NULL) {
        printf("文件不存在或打开失败！\n");
        return NULL;
    }

    Book* head = NULL;
    Book* tail = NULL;

    while (1) {
        Book* newNode = (Book*)malloc(sizeof(Book));
        newNode->next = NULL;

        size_t ret = fread(newNode, sizeof(Book) - sizeof(Book*), 1, fp);
        if (ret != 1) {
            free(newNode);
            break;
        }

        if (head == NULL) {
            head = newNode;
            tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
    }

    fclose(fp);
    printf("从文件 %s 加载图书成功！\n", filename);
    return head;
}

// ===================== 释放链表内存 =====================
void freeBookList(Book** head) {
    if (*head == NULL) return;

    Book* p = *head;
    while (p != NULL) {
        Book* temp = p;
        p = p->next;
        free(temp);
    }
    *head = NULL;
}