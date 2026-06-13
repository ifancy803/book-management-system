#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// 书籍结构体定义
struct bookdata {
    char type[20];     // 书籍类型
    int num;           // 书籍编号
    char Name[50];     // 书名
    char author[50];   // 作者
    float price;       // 价格
    int lendnum;       // 已借出数量
    int nolend;        // 未借出数量
};

typedef struct bookdata Book;

// 定义数组最大容量和当前书籍数量
#define MAX_BOOKS 100  // 最多存储100本书
Book bookArray[MAX_BOOKS];  // 书籍数组
int bookCount = 0;          // 当前书籍数量

// 函数声明
void createBook(int index);                  // 创建单本书籍（存入数组指定位置）
void addBook();                              // 添加书籍到数组
void printBookList();                        // 打印书籍列表
int writeBookToFile(const char* filename);   // 写入数组数据到文件
int readBookFromFile(const char* filename);  // 从文件读取数据到数组
void showMenu();                             // 显示菜单

// 主函数
int main() {
    int choice;
    //------------------------------------- 
    //程序开始，自动读取文件数据到链表中
    //------------------------------------- 
    while (1) {
        showMenu();
        scanf("%d", &choice);
        getchar(); // 吸收换行符

        switch (choice) {
            case 1:
                if (bookCount >= MAX_BOOKS) {
                    printf("书籍库已满，无法添加新书籍！\n");
                    break;
                }
                addBook();
                break;
            case 2:
                printBookList();
                break;
            case 3:
                writeBookToFile("book_array.dat");
                break;
            case 4:
                bookCount = 0; // 清空当前数据
                readBookFromFile("book_array.dat");
                break;
            case 0:
                printf("程序退出，感谢使用！\n");
                return 0;
            default:
                printf("输入错误，请选择正确的选项！\n");
        }
    }
	//------------------------------------- 
    //结束时，自动把所有文件重新写入文件中
    //-------------------------------------
    return 0;
}

// 显示菜单
void showMenu() {
    printf("\n========== 图书管理系统 ==========\n");
    printf("1. 添加书籍\n");
    printf("2. 显示所有书籍\n");
    printf("3. 保存书籍到二进制文件\n");
    printf("4. 从二进制文件加载书籍\n");
    printf("0. 退出程序\n");
    printf("==================================\n");
    printf("请输入选择：");
}

// 创建单本书籍（存入数组指定索引位置）
void createBook(int index) {
    Book *newBook = &bookArray[index]; // 指向数组指定位置

    printf("请输入书籍类型：");
    gets(newBook->type);
    printf("请输入书籍编号：");
    scanf("%d", &newBook->num);
    getchar();
    printf("请输入书名：");
    gets(newBook->Name);
    printf("请输入作者：");
    gets(newBook->author);
    printf("请输入价格：");
    scanf("%f", &newBook->price);
    printf("请输入已借出数量：");
    scanf("%d", &newBook->lendnum);
    printf("请输入未借出数量：");
    scanf("%d", &newBook->nolend);
    getchar();
}

// 添加书籍到数组
void addBook() {
    createBook(bookCount); // 存入当前最后位置
    bookCount++;           // 数量+1
    printf("书籍添加成功！\n");
}

// 打印书籍列表
void printBookList() {
    if (bookCount == 0) {
        printf("暂无书籍数据！\n");
        return;
    }

    system("cls"); // 清屏（windows专属）
    printf("\n%-8s%6s%10s%10s%8s%8s%8s\n", "类型","编号","书名","作者","价格","已借出","未借出");
    printf("-----------------------------------------------------------\n");
    
    for (int i = 0; i < bookCount; i++) {
        printf("%-8s", bookArray[i].type);
        printf("%6d", bookArray[i].num);
        printf("%10s", bookArray[i].Name);
        printf("%10s", bookArray[i].author);
        printf("  %4.2f", bookArray[i].price);
        printf("%8d", bookArray[i].lendnum);
        printf("%8d\n", bookArray[i].nolend);
    }
}

// 将数组数据写入二进制文件
int writeBookToFile(const char* filename) {
    FILE* fp = fopen(filename, "wb");
    if (fp == NULL) {
        printf("文件打开失败！\n");
        return 0;
    }

    // 先写入书籍数量，再写入所有书籍数据
    fwrite(&bookCount, sizeof(int), 1, fp);
    fwrite(bookArray, sizeof(Book), bookCount, fp);

    fclose(fp);
    printf("共 %d 本数据已保存到文件：%s\n", bookCount, filename);
    return 1;
}

// 从二进制文件读取数据到数组
int readBookFromFile(const char* filename) {
    FILE* fp = fopen(filename, "rb");
    if (fp == NULL) {
        printf("文件打开失败！\n");
        return 0;
    }

    // 先读取书籍数量
    int readCount = 0;
    fread(&readCount, sizeof(int), 1, fp);
    
    // 校验数量合法性
    if (readCount > MAX_BOOKS || readCount < 0) {
        printf("文件数据异常！\n");
        fclose(fp);
        return 0;
    }

    // 读取书籍数据到数组
    fread(bookArray, sizeof(Book), readCount, fp);
    bookCount = readCount; // 更新当前书籍数量

    fclose(fp);
    printf("从文件 %s 加载 %d 本数据成功！\n", filename, bookCount);
    return 1;
}