#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h> // For getch()
#include <time.h>

#define MAX_USERNAME 50
#define MAX_PASSWORD 50
#define MAX_PORTFOLIO_STOCKS 50

#define USERS_AUTH_FILE "users_auth.dat"
#define MARKET_DATA_FILE "market_data.csv"

#define MAX_SECTORS_FROM_FILE 20
#define MAX_STOCKS_PER_SECTOR_FROM_FILE 30
#define MAX_LINE_LEN 256

// Structure for a stock
typedef struct {
    char name[50];
    float price;
} Stock;

// Structure for a sector
typedef struct {
    char name[50];
    Stock stocks[MAX_STOCKS_PER_SECTOR_FROM_FILE];
    int numStocks;
} Sector;

// Structure for a stock owned by the user
typedef struct {
    char name[50];
    float purchasePrice;
    int quantity;
} UserStock;

// Structure to hold all data for a single user's profile
typedef struct {
    float accountBalance;
    float totalInvested;
    UserStock portfolio[MAX_PORTFOLIO_STOCKS];
    int numPortfolioStocks;
} UserProfileData;

// Structure for storing user credentials
typedef struct {
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
} UserCredential;


    // Global sectors array - DYNAMICALLY LOADED
    Sector sectors[MAX_SECTORS_FROM_FILE];
    int numSectors = 0;

    // Global variables for the currently logged-in user
    UserProfileData currentUserData;
    char currentLoggedInUsername[MAX_USERNAME] = "";

    // --- Utility Functions ---
    void flushInputBuffer() {
        // Read the next token as a string
        char buffer[100];
        if (fgets(buffer, sizeof(buffer), stdin)) {
            // Check if the input is an integer with more than 2 digits
            char *endptr;
            long val = strtol(buffer, &endptr, 10);
            // If the input is an integer and has more than 2 digits
            if (endptr != buffer && (val >= 100 || val <= -100)) {
                // Already flushed the line with fgets, nothing more to do
                return;
            }
            // If there is leftover input (user entered more after the number), flush the rest
            if (strchr(buffer, '\n') == NULL) {
                int ch;
                while ((ch = getchar()) != '\n' && ch != EOF);
            }
        }
    }

int isValidPassword(const char* password) {
    int len = strlen(password);
    if (len < 10) return 0;
    int hasSpecial = 0, hasUpper = 0;
    for (int i = 0; i < len; i++) {
        if (!isalnum(password[i])) hasSpecial = 1;
        if (isupper(password[i])) hasUpper = 1;
    }
    return (hasSpecial && hasUpper);
}

void getPassword(char* password) {
    int index = 0;
    char ch;
    while ((ch = getch()) != '\r' && ch != '\n') {
        if (ch == 8 || ch == 127) {
            if (index > 0) {
                index--;
                printf("\b \b");
            }
        } else if (ch == 0 || ch == 224) {
            getch();
            continue;
        } else if (index < MAX_PASSWORD - 1) {
            password[index++] = ch;
            printf("*");
        }
    }
    password[index] = '\0';
    printf("\n");
}

void updateStockPrices(Sector *sec) {
    if (sec == NULL) return;
    for (int i = 0; i < sec->numStocks; i++) {
        float changePercent = ((rand() % 101) - 50) / 1000.0f;
        sec->stocks[i].price *= (1 + changePercent);
        if (sec->stocks[i].price < 1.0f && sec->stocks[i].price !=0) sec->stocks[i].price = 1.0f;
        else if (sec->stocks[i].price < 0) sec->stocks[i].price = 0;
    }
}

float getCurrentStockPrice(const char* stockName) {
    for (int i = 0; i < numSectors; i++) {
        for (int j = 0; j < sectors[i].numStocks; j++) {
            if (strcmp(sectors[i].stocks[j].name, stockName) == 0) {
                return sectors[i].stocks[j].price;
            }
        }
    }
    return -1.0f;
}

// --- Function to Load Market Data from CSV ---
void loadMarketData() {
    FILE* fp = fopen(MARKET_DATA_FILE, "r");
    if (fp == NULL) {
        perror("Error opening market data file (market_data.csv)");
        printf("Please ensure '%s' exists in the same directory as the executable.\n", MARKET_DATA_FILE);
        printf("And that it contains data like: SectorName,StockName,Price\n");
        printf("Exiting due to missing market data.\n");
        exit(EXIT_FAILURE);
    }

    char line[MAX_LINE_LEN];
    numSectors = 0;

    while (fgets(line, sizeof(line), fp)) {
        char sectorName[50];
        char stockName[50];
        float stockPrice;

        line[strcspn(line, "\n")] = 0;
        line[strcspn(line, "\r")] = 0;

        char* token_sector = strtok(line, ",");
        char* token_stock = strtok(NULL, ",");
        char* token_price = strtok(NULL, ",");

        if (token_sector == NULL || token_stock == NULL || token_price == NULL) {
            // This will use the original line buffer, which might be partially modified by strtok
            // For a more accurate original line, copy 'line' before strtok.
            // fprintf(stderr, "Warning: Malformed or incomplete line in CSV: %s\n", line_copy_for_error_reporting);
            continue;
        }
        
        strncpy(sectorName, token_sector, sizeof(sectorName) - 1);
        sectorName[sizeof(sectorName)-1] = '\0';
        strncpy(stockName, token_stock, sizeof(stockName) - 1);
        stockName[sizeof(stockName)-1] = '\0';
        stockPrice = atof(token_price);

        int sectorIndex = -1;
        for (int i = 0; i < numSectors; i++) {
            if (strcmp(sectors[i].name, sectorName) == 0) {
                sectorIndex = i;
                break;
            }
        }

        if (sectorIndex == -1) {
            if (numSectors < MAX_SECTORS_FROM_FILE) {
                sectorIndex = numSectors;
                strncpy(sectors[sectorIndex].name, sectorName, sizeof(sectors[sectorIndex].name) - 1);
                sectors[sectorIndex].name[sizeof(sectors[sectorIndex].name)-1] = '\0';
                sectors[sectorIndex].numStocks = 0;
                numSectors++;
            } else {
                fprintf(stderr, "Warning: Max number of sectors (%d) reached. Cannot add new sector '%s'.\n", MAX_SECTORS_FROM_FILE, sectorName);
                continue;
            }
        }

        if (sectors[sectorIndex].numStocks < MAX_STOCKS_PER_SECTOR_FROM_FILE) {
            int stockIdx = sectors[sectorIndex].numStocks;
            strncpy(sectors[sectorIndex].stocks[stockIdx].name, stockName, sizeof(sectors[sectorIndex].stocks[stockIdx].name) - 1);
            sectors[sectorIndex].stocks[stockIdx].name[sizeof(sectors[sectorIndex].stocks[stockIdx].name)-1] = '\0';
            sectors[sectorIndex].stocks[stockIdx].price = stockPrice;
            sectors[sectorIndex].numStocks++;
        } else {
            fprintf(stderr, "Warning: Max stocks per sector (%d) reached for sector '%s'. Cannot add stock '%s'.\n", MAX_STOCKS_PER_SECTOR_FROM_FILE, sectorName, stockName);
        }
    }

    fclose(fp);
    if (numSectors > 0) {
        printf("Market data loaded: %d unique sectors.\n", numSectors);
    } else {
        printf("Warning: No market data was loaded. The CSV file might be empty or incorrectly formatted.\n");
    }
}

// --- File Handling Helper Functions (User Profile & Auth) ---
void saveCurrentUserProfile() {
    if (strlen(currentLoggedInUsername) == 0) return;
    char profileFilename[MAX_USERNAME + 15];
    sprintf(profileFilename, "%s_profile.dat", currentLoggedInUsername);
    FILE* fp = fopen(profileFilename, "wb");
    if (fp == NULL) {
        printf("Critical Error: Could not save profile data for %s.\n", currentLoggedInUsername);
        perror("Reason"); return;
    }
    if (fwrite(&currentUserData, sizeof(UserProfileData), 1, fp) != 1) {
        printf("Error writing profile data for %s.\n", currentLoggedInUsername);
    }
    fclose(fp);
}

int loadUserProfile(const char* username) {
    char profileFilename[MAX_USERNAME + 15];
    sprintf(profileFilename, "%s_profile.dat", username);
    FILE* fp = fopen(profileFilename, "rb");
    if (fp == NULL) { /*perror("loadUserProfile: fopen failed");*/ return 0; } // perror can be noisy
    if (fread(&currentUserData, sizeof(UserProfileData), 1, fp) != 1) {
        //perror("loadUserProfile: fread failed");
        fclose(fp); return 0;
    }
    fclose(fp);
    strcpy(currentLoggedInUsername, username);
    return 1;
}

int usernameExists(const char* username) {
    FILE* fp = fopen(USERS_AUTH_FILE, "rb");
    if (fp == NULL) { return 0; }
    UserCredential cred;
    int found = 0;
    while (fread(&cred, sizeof(UserCredential), 1, fp) == 1) {
        if (strcmp(cred.username, username) == 0) {
            found = 1; break;
        }
    }
    fclose(fp);
    return found;
}

// --- Core Functions ---
void addFunds() {
    if (strlen(currentLoggedInUsername) == 0) { printf("Please login first to add funds.\n"); return; }
    float amount;
    printf("Enter amount to add (Rs.): ");
    if (scanf("%f", &amount) != 1) { flushInputBuffer(); printf("Invalid input. Please enter a number.\n"); return; }
    flushInputBuffer();
    if (amount > 0) {
        currentUserData.accountBalance += amount;
        printf("Funds added successfully. New balance: Rs. %.2f\n", currentUserData.accountBalance);
        saveCurrentUserProfile();
    } else { printf("Invalid amount entered. Amount must be positive.\n"); }
}

void signup() {
    UserCredential newUserCred; char confirmPassword[MAX_PASSWORD];
    printf("\n--- SIGN UP ---\n");
    printf("Enter Username: ");
    scanf("%49s", newUserCred.username); flushInputBuffer();
    if (usernameExists(newUserCred.username)) { printf("Username '%s' already exists. Please choose a different one.\n", newUserCred.username); return; }
    printf("\nPassword requirements:\n");
    printf(" - At least 10 characters\n");
    printf(" - At least 1 special character\n");
    printf(" - At least 1 uppercase letter\n");
    while (1) {
        printf("Enter Password: "); getPassword(newUserCred.password);
        if (!isValidPassword(newUserCred.password)) { printf("Password does not meet requirements. Please try again.\n"); continue; }
        printf("Confirm Password: "); getPassword(confirmPassword);
        if (strcmp(newUserCred.password, confirmPassword) == 0) break;
        else printf("Passwords do not match. Please try again.\n");
    }
    FILE* fpAuth = fopen(USERS_AUTH_FILE, "ab");
    if (fpAuth == NULL) { printf("Critical Error: Could not open users authentication file for writing.\n"); perror("Reason"); return; }
    if(fwrite(&newUserCred, sizeof(UserCredential), 1, fpAuth) !=1) {printf("Error writing user credential.\n"); fclose(fpAuth); return;}
    fclose(fpAuth);
    UserProfileData nUP = {0.0f, 0.0f, {}, 0}; // Initialize portfolio correctly
    char pF[MAX_USERNAME+15]; sprintf(pF, "%s_profile.dat", newUserCred.username);
    FILE* fpP = fopen(pF, "wb");
    if (fpP == NULL) { printf("Critical Error: Could not create profile file for %s.\n",newUserCred.username); perror("Reason"); return; }
    if(fwrite(&nUP, sizeof(UserProfileData), 1, fpP) != 1) {printf("Error writing initial profile data.\n");}
    fclose(fpP);
    printf("User '%s' signed up successfully.\n", newUserCred.username);
}

int login() {
    char uN[MAX_USERNAME], pW[MAX_PASSWORD];
    printf("\n--- LOGIN ---\n");
    printf("Username: ");
    scanf("%49s", uN); flushInputBuffer();
    printf("Password: "); getPassword(pW);
    FILE* fp = fopen(USERS_AUTH_FILE, "rb");
    if (fp == NULL) { printf("No users registered yet, or users authentication file missing. Please sign up.\n"); return 0; }
    UserCredential cred; int f=0, pM=0;
    while(fread(&cred, sizeof(UserCredential),1,fp)==1){ if(strcmp(uN,cred.username)==0){f=1; if(strcmp(pW,cred.password)==0)pM=1; break;}}
    fclose(fp);
    if(f&&pM){if(loadUserProfile(uN)){printf("Login successful! Welcome, %s.\n", uN);return 1;}else{printf("Login failed: Could not load user profile for %s.\n", uN);strcpy(currentLoggedInUsername,"");return 0;}}
    else if(f) printf("Invalid password for user %s.\n", uN); else printf("Username '%s' not found. Please sign up or check your username.\n", uN);
    return 0;
}

void addStocks() {
    if (strlen(currentLoggedInUsername) == 0) { printf("Please login first to add stocks.\n"); return; }
    if (numSectors == 0) { printf("Market data not loaded or no sectors available. Cannot add stocks.\n"); return; }
    int secC = 0, stkC, qty;

    // Sector selection loop
    while (1) {
        printf("\nSelect a Sector:\n");
        for(int i=0;i<numSectors;i++) printf("  %d. %s\n", i+1, sectors[i].name);
        printf("Enter sector number (1-%d, or 0 to go back): ", numSectors); 
        if(scanf("%d",&secC)!=1){
            flushInputBuffer();
            printf("Error: Please enter a valid number for sector selection.\n");
            continue;
        }
        flushInputBuffer();
        if(secC==0) return;
        if(secC<1||secC>numSectors){
            printf("Error: Sector number must be between 1 and %d.\n", numSectors);
            continue;
        }
        break; // Valid sector selected
    }

    updateStockPrices(&sectors[secC-1]); // Update only chosen sector for current prices
    Sector* chS = &sectors[secC-1];
    if(chS->numStocks==0){printf("No stocks available in the selected sector '%s'.\n",chS->name);return;}

    printf("\nStocks in %s sector:\n", chS->name);
    for(int i=0;i<chS->numStocks;i++) printf("  %d. %s - Rs. %.2f\n",i+1,chS->stocks[i].name,chS->stocks[i].price);
    printf("Enter stock number to buy (1-%d, or 0 to cancel): ", chS->numStocks); 
    if(scanf("%d",&stkC)!=1){flushInputBuffer();printf("Invalid input for stock.\n");return;} flushInputBuffer();
    if(stkC==0){printf("Operation cancelled.\n");return;} if(stkC<1||stkC>chS->numStocks){printf("Invalid stock selection.\n");return;}

    Stock selS = chS->stocks[stkC-1];
    printf("Enter quantity to buy for %s: ", selS.name); if(scanf("%d",&qty)!=1){flushInputBuffer();printf("Invalid input for quantity.\n");return;} flushInputBuffer();
    if(qty<=0){printf("Invalid quantity. Please enter a positive quantity.\n");return;} if(selS.price==0&&qty>0){printf("Cannot buy %s as its price is Rs. 0.00.\n",selS.name);return;}

    float tC = selS.price*qty;
    if(currentUserData.accountBalance<tC){printf("Insufficient funds to purchase %d stocks of %s (Total Cost: Rs. %.2f).\n", qty, selS.name, tC);return;}
    if(currentUserData.numPortfolioStocks>=MAX_PORTFOLIO_STOCKS){printf("Portfolio is full. Cannot add more new stock lots.\n");return;}

    currentUserData.accountBalance-=tC; currentUserData.totalInvested+=tC;
    UserStock* pS = &currentUserData.portfolio[currentUserData.numPortfolioStocks++]; // Add to portfolio
    strcpy(pS->name,selS.name); pS->purchasePrice=selS.price; pS->quantity=qty;

    printf("Purchased %d stocks of %s at Rs. %.2f (Total: Rs. %.2f)\n", qty,selS.name,selS.price, tC);
    printf("Account Balance: Rs. %.2f\n",currentUserData.accountBalance);
    printf("Total Invested (Cumulative Purchase Cost): Rs. %.2f\n", currentUserData.totalInvested);
    saveCurrentUserProfile();
}

void sellStocks() {
    if (strlen(currentLoggedInUsername) == 0) { printf("Please login first to sell stocks.\n"); return; }
    if (currentUserData.numPortfolioStocks == 0) { printf("You have no stocks to sell.\n"); return; }
    if (numSectors == 0) { printf("Market data not available. Cannot determine current prices to sell.\n"); return; }
    
    printf("\n--- Sell Stocks ---\n");
    printf("Your Portfolio:\n");
    printf("No. | Stock Name                | Quantity | Purchase Price | Current Price\n");
    printf("----|---------------------------|----------|----------------|---------------\n");
    for(int i=0;i<numSectors;i++)updateStockPrices(&sectors[i]); // Update all market prices
    for(int i=0;i<currentUserData.numPortfolioStocks;i++){
        UserStock*oS=&currentUserData.portfolio[i];float cP=getCurrentStockPrice(oS->name);
        printf("%-3d | %-25s | %-8d | %-14.2f | ",i+1,oS->name,oS->quantity,oS->purchasePrice);
        if(cP>=0)printf("%.2f\n",cP);else printf("N/A (Market Error)\n");
    }
    printf("------------------------------------------------------------------------\n");
    
    int stkC, qtyS;
    printf("Enter the number of the stock to sell (or 0 to cancel): "); 
    if(scanf("%d",&stkC)!=1){flushInputBuffer();printf("Invalid input.\n");return;} flushInputBuffer();
    if(stkC==0){printf("Sell operation cancelled.\n");return;}if(stkC<1||stkC>currentUserData.numPortfolioStocks){printf("Invalid stock selection.\n");return;}
    
    int pI=stkC-1; UserStock*sTS=&currentUserData.portfolio[pI];
    printf("Enter quantity of %s to sell (you own %d): ",sTS->name,sTS->quantity); 
    if(scanf("%d",&qtyS)!=1){flushInputBuffer();printf("Invalid input for quantity.\n");return;} flushInputBuffer();
    if(qtyS<=0||qtyS>sTS->quantity){printf("Invalid quantity. Sell between 1 and %d.\n",sTS->quantity);return;}
    
    float cP=getCurrentStockPrice(sTS->name);
    if(cP<0){printf("Error: Current price for %s is unavailable in the market. Sale aborted.\n",sTS->name);return;}
    if(cP==0){ char conf; printf("Warning: The current market price for %s is Rs. 0.00.\n",sTS->name);
                 printf("Selling at this price will yield Rs. 0.00 for %d shares.\n",qtyS);
                 printf("Do you want to proceed with the sale? (y/n): "); scanf(" %c",&conf);flushInputBuffer(); 
                 if(tolower(conf)!='y'){printf("Sale cancelled by user.\n");return;}}
    
    float proceeds=cP*qtyS; float costSold=sTS->purchasePrice*qtyS;
    currentUserData.accountBalance+=proceeds; sTS->quantity-=qtyS;
    
    printf("Sold %d shares of %s at Rs. %.2f each.\n",qtyS,sTS->name,cP);
    printf("Proceeds from sale: Rs. %.2f\n",proceeds);
    printf("Cost of shares sold: Rs. %.2f\n",costSold);
    printf("Realized Profit/Loss from this sale: Rs. %.2f\n",proceeds-costSold);
    
    if(sTS->quantity==0){
        printf("%s removed from portfolio as quantity is now zero.\n",sTS->name);
        for(int j=pI;j<currentUserData.numPortfolioStocks-1;j++) currentUserData.portfolio[j]=currentUserData.portfolio[j+1];
        currentUserData.numPortfolioStocks--;
    }
    printf("New Account Balance: Rs. %.2f\n",currentUserData.accountBalance);
    saveCurrentUserProfile();
}

void viewStocks() {
    if (strlen(currentLoggedInUsername) == 0) { printf("Please login first to view your portfolio.\n"); return; }
    if (numSectors > 0) {for(int i=0;i<numSectors;i++)updateStockPrices(&sectors[i]);}
    else {printf("Market data not available. Current prices may not be up to date.\n");}

    printf("\n--- Your Portfolio (%s) ---\n", currentLoggedInUsername);
    printf("Account Balance: Rs. %.2f\n", currentUserData.accountBalance);
    printf("Total Invested (Cumulative Purchase Cost): Rs. %.2f\n\n", currentUserData.totalInvested);
    if (currentUserData.numPortfolioStocks == 0) { printf("You do not own any stocks.\n"); return; }
    
    printf("Holdings:\n");
    printf("---------------------------------------------------------------------------------------\n");
    printf("Stock Name                | Qty | Purchase Price | Current Price | Profit/Loss (Rs.)\n");
    printf("---------------------------------------------------------------------------------------\n");
    float totVal=0, totCost=0;
    for(int i=0;i<currentUserData.numPortfolioStocks;i++){
        UserStock*oS=&currentUserData.portfolio[i];float cP=getCurrentStockPrice(oS->name);
        float pOrL = (cP<0?0:(cP-oS->purchasePrice)*oS->quantity); // If cP is -1 (not found), treat P/L as 0 for this stock
        
        printf("%-25s | %3d | %14.2f | ",oS->name,oS->quantity,oS->purchasePrice);
        if (cP < 0) {
            printf("%13s | %s\n", "N/A", "Market Price Unavailable");
        } else {
            printf("%13.2f | ", cP);
            if(pOrL>=0)printf("+%.2f\n",pOrL);else printf("%.2f\n",pOrL);
        }
        
        if(cP>=0) totVal+=cP*oS->quantity; 
        totCost+=oS->purchasePrice*oS->quantity;
    }
    printf("---------------------------------------------------------------------------------------\n");
    printf("Total Cost Basis of Current Holdings: Rs. %.2f\n", totCost);
    printf("Total Current Portfolio Value: Rs. %.2f\n", totVal);
    if (totCost > 0 || totVal > 0) {
        float overallPnL = totVal-totCost;
        printf("Overall Unrealized Profit/Loss on Current Holdings: Rs. ");
        if(overallPnL>=0)printf("+%.2f\n",overallPnL);else printf("%.2f\n",overallPnL);
    } else {
         printf("Overall Unrealized Profit/Loss on Current Holdings: Rs. +0.00\n");
    }
    printf("---------------------------------------------------------------------------------------\n");
}

// --- Utility Function for Safe Integer Input with Error Messages ---
int getSafeIntInput(const char* prompt, int min, int max) {
    char buffer[100];
    int value;
    while (1) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            printf("Input error. Please try again.\n");
            continue;
        }
        // Remove newline
        buffer[strcspn(buffer, "\n")] = 0;
        // Check for non-digit characters
        int isNumber = 1;
        for (int i = 0; buffer[i]; i++) {
            if (!isdigit(buffer[i]) && !(i == 0 && buffer[i] == '-')) {
                isNumber = 0;
                break;
            }
        }
        if (!isNumber) {
            printf("Error: Only numeric input is allowed. Please try again.\n");
            continue;
        }
        value = atoi(buffer);
        // Check for more than 2 digits
        if (abs(value) >= 100) {
            printf("Error: Please enter a number with at most 2 digits.\n");
            continue;
        }
        if (value < min || value > max) {
            printf("Error: Please enter a number between %d and %d.\n", min, max);
            continue;
        }
        return value;
    }
}

// MODIFIED stockManagementMenu
void stockManagementMenu() {
    int choice;
    do {
        printf("\n--- Stock Management Menu (%s) ---\n", currentLoggedInUsername); // User context
        printf("1. Add Funds\n");
        printf("2. Add Stocks (Buy)\n");
        printf("3. Sell Stocks\n");
        printf("4. View Portfolio\n");
        printf("5. Logout\n");
        printf("Enter your choice: ");

        if(scanf("%d",&choice)!=1){
            flushInputBuffer();
            printf("Invalid input. Please enter a number.\n");
            choice=0; // Reset choice to avoid infinite loop on char input
            continue;
        }
        flushInputBuffer(); // Consume the newline

        switch(choice){
            case 1: addFunds(); break;
            case 2: addStocks(); break;
            case 3: sellStocks(); break;
            case 4: viewStocks(); break;
            case 5:
                printf("Logging out %s...\n", currentLoggedInUsername);
                saveCurrentUserProfile();
                strcpy(currentLoggedInUsername,"");
                memset(&currentUserData,0,sizeof(UserProfileData)); // Clear sensitive data
                break;
            default: printf("Invalid choice. Please try again.\n");
        }
    } while(choice!=5);
}

// MODIFIED main
int main() {
    srand(time(NULL));
    loadMarketData(); 
    if (numSectors == 0) {
      printf("CRITICAL: No market data could be loaded from '%s'.\n", MARKET_DATA_FILE);
      printf("The program might not function as expected or may crash when accessing market data.\n");
      printf("Please check the CSV file format and content.\n");
      // return 1; // Optionally exit if market data is absolutely critical
    }

    int choice;
    do {
        printf("\n=== Welcome to the Stock Management System ===\n"); // Title
        printf("1. Sign Up\n");
        printf("2. Login\n");
        printf("3. Exit\n");
        printf("Enter your choice: ");

        if(scanf("%d",&choice)!=1){
            flushInputBuffer();
            printf("Invalid input. Please enter a number.\n");
            choice=0; // Reset choice
            continue;
        }
        flushInputBuffer(); // Consume the newline

        switch(choice){
            case 1: signup(); break;
            case 2:
                if(login()){
                    // Login function already prints welcome message
                    // printf("\nLogged in. Current Status for %s:\n", currentLoggedInUsername);
                    // printf("Account Balance: Rs. %.2f\n", currentUserData.accountBalance);
                    // printf("Total Invested (Cumulative Purchase Cost): Rs. %.2f\n", currentUserData.totalInvested);
                    stockManagementMenu();
                }
                break;
            case 3:
                printf("Exiting the system...\n");
                if(strlen(currentLoggedInUsername)>0){ // If user is somehow still logged in (e.g. abnormal exit path)
                    printf("Saving data for %s before exiting.\n", currentLoggedInUsername);
                    saveCurrentUserProfile();
                }
                return 0;
            default: printf("Invalid choice. Please try again.\n");
        }
    } while(1); // Loop indefinitely until choice 3 (Exit) is selected
    return 0;
}
