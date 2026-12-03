//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int lab_pos;             // 실험실 노드의 위치 (실험 노드에서 이동할 곳), 없으면 -1


// 플레이어 구조체 형식 정의 (typedef struct)
typedef struct player {
    char name[MAX_CHARNAME];
    int  position;              // 현재 위치 (노드 번호)
    int  energy;                // 현재 에너지 (실험으로 음수가 될 수 있음)
    int  accumCredit;           // 누적 학점
    int  flag_graduate;         // 졸업 여부
    int  flag_experiment;       // 실험중 상태 여부
    int  exp_threshold;         // 실험 성공 기준값 (실험 노드에서 랜덤으로 지정)
} player_t;

// 플레이어 구조체 배열 : 플레이어 수 입력 후 동적 메모리 할당
static player_t *cur_player;
static int player_nr;


//function prototypes
void  flushLine(void);                            // 입력 버퍼의 남은 줄 비우기
int   isGraduated(void);                          // 졸업한 플레이어가 있는지 확인
void  generatePlayers(int n, int initEnergy);     // 플레이어 생성
void  printPlayerStatus(void);                    // 매 턴 시작 시 모든 플레이어 상태 출력
int   rolldie(int player);                        // 주사위 굴리기 ('g' 입력 시 성적 출력)
void  goForward(int player, int step);            // 주사위 수만큼 이동 (졸업 여부 확인)
void  actionNode(int player);                     // 도착한 노드에서의 동작
void  printGrades(int player);                    // 플레이어의 수강 이력 출력
float calcAverageGrade(int player);               // 평균 평점 계산 (학점 가중 평균, 4.3 만점)
smmGrade_e takeLecture(int player, char *lectureName, int credit); // 강의 수강 (성적 생성 및 저장)
void* findGrade(int player, char *lectureName);   // 수강 이력에서 강의 검색



// 입력 버퍼에 남은 문자를 줄 끝까지 버림 (fflush(stdin) 대신 사용)
void flushLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}


// 졸업한 플레이어가 있으면 1, 없으면 0
int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_graduate == 1)
            return 1;
    }
    return 0;
}


// 플레이어 생성 : 이름 입력, 집에서 출발, 에너지는 집 노드의 보충 에너지로 초기화
void generatePlayers(int n, int initEnergy)
{
    int i;
    for (i = 0; i < n; i++)
    {
        printf("Input player %i's name : ", i);
        if (scanf("%s", cur_player[i].name) != 1)
            strcpy(cur_player[i].name, "player");
        flushLine();

        cur_player[i].position        = 0;
        cur_player[i].energy          = initEnergy;
        cur_player[i].accumCredit     = 0;
        cur_player[i].flag_graduate   = 0;
        cur_player[i].flag_experiment = 0;
        cur_player[i].exp_threshold   = 0;
    }
}


// 턴 시작 시 모든 플레이어의 상태 출력 (위치, 실험중 상태, 누적 학점, 현재 에너지)
void printPlayerStatus(void)
{
    int i;
    void* boardObj;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        boardObj = smmdb_getData(LISTNO_NODE, cur_player[i].position);

        printf("%-10s at %2i.%-14s %s credit %2i (avg %.2f), energy %i\n",
               cur_player[i].name,
               cur_player[i].position,
               smmObj_getObjectName(boardObj),
               cur_player[i].flag_experiment ? "[실험중]" : "        ",
               cur_player[i].accumCredit,
               calcAverageGrade(i),
               cur_player[i].energy);
    }
    printf("===================================================================\n");
}


// 수강 이력 출력 : LISTNO_OFFSET_GRADE + player 번 리스트에서 하나씩 꺼내 강의 이름, 학점, 성적 출력
void printGrades(int player)
{
    int i;
    void* gradeObj;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n------------- %s's grade history (%i lectures) -------------\n",
           cur_player[player].name, len);
    for (i = 0; i < len; i++)
    {
        gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %-20s credit %2i, grade %-2s (%.1f)\n",
               smmObj_getObjectName(gradeObj),
               smmObj_getObjectCredit(gradeObj),
               smmObj_getGradeName(smmObj_getObjectGrade(gradeObj)),
               smmObj_getGradePoint(smmObj_getObjectGrade(gradeObj)));
    }
    printf("  => total credit %i, average grade %.2f / 4.3\n",
           cur_player[player].accumCredit, calcAverageGrade(player));
    printf("---------------------------------------------------------------\n");
}


// 평균 평점 : (각 과목 평점 × 학점)의 합 ÷ 총 이수 학점, 수강한 강의가 없으면 0.0
float calcAverageGrade(int player)
{
    int i;
    void* gradeObj;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float sum = 0.0f;

    for (i = 0; i < len; i++)
    {
        gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        sum         += smmObj_getGradePoint(smmObj_getObjectGrade(gradeObj)) * smmObj_getObjectCredit(gradeObj);
        totalCredit += smmObj_getObjectCredit(gradeObj);
    }

    if (totalCredit == 0)
        return 0.0f;
    return sum / totalCredit;
}


// 수강 이력 검색 : 같은 이름의 강의가 있으면 그 구조체 포인터, 없으면 NULL
void* findGrade(int player, char *lectureName)
{
    int i;
    void* gradeObj;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < len; i++)
    {
        gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(gradeObj), lectureName) == 0)
            return gradeObj;
    }
    return NULL;
}


// 강의 수강 : 성적(A+ ~ C- 중 랜덤) 구조체를 만들어 플레이어의 수강 이력 리스트에 추가
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % SMMGRADE_NUM);
    void* gradeObj;

    gradeObj = smmObj_genObject(lectureName, SMMNODE_OBJTYPE_GRADE, SMMNODE_TYPE_LECTURE, credit, 0, grade);
    if (gradeObj == NULL)
        printf("[ERROR] failed to allocate memory for the grade\n");
    else
        smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradeObj);

    return grade;
}


// 주사위 굴리기 : 'g' 입력 시 성적 출력 후 굴림
int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c == EOF)                       // 입력이 끝나면 (Ctrl+Z / Ctrl+D) 게임 중단
    {
        printf("\n[ERROR] input stream ended. quit the game.\n");
        exit(-1);
    }
    if (c != '\n')
        flushLine();

    if (c == 'g')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


// 주사위 결과만큼 한 칸씩 이동하며 거치는 노드 이름을 모두 출력
//    - 마지막 노드 다음은 첫번째 노드(집)
//    - 집을 지나가는 순간 집의 보충 에너지만큼 에너지 보충
//    - 졸업 학점 이상을 이수한 상태로 집으로 이동하면 졸업 → 즉시 이동 종료
void goForward(int player, int step)
{
    int i;
    void* boardObj;

    printf("  => %s moves : ", cur_player[player].name);
    for (i = 0; i < step; i++)
    {
        cur_player[player].position = (cur_player[player].position + 1) % board_nr;

        boardObj = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        printf("%s ", smmObj_getObjectName(boardObj));

        if (smmObj_getObjectType(boardObj) == SMMNODE_TYPE_HOME)
        {
            if (cur_player[player].accumCredit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                printf("\n  => %s came home with %i credits → GRADUATED!",
                       cur_player[player].name, cur_player[player].accumCredit);
                break;
            }

            cur_player[player].energy += smmObj_getObjectEnergy(boardObj);
            printf("(energy +%i) ", smmObj_getObjectEnergy(boardObj));
        }
    }
    printf("\n");
}


// 도착한 노드의 유형에 따른 동작
void actionNode(int player)
{
    void* boardObj = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    char* name     = smmObj_getObjectName(boardObj);
    int   type     = smmObj_getObjectType(boardObj);
    int   credit   = smmObj_getObjectCredit(boardObj);
    int   energy   = smmObj_getObjectEnergy(boardObj);
    void* cardObj;
    void* gradeObj;
    smmGrade_e grade;
    int   answer;
    int   die_result;

    printf("  => %s is at %s (%s)\n",
           cur_player[player].name, name, smmObj_getTypeName(type));

    switch(type)
    {
        // 강의 : 에너지가 소요 에너지 이상이고 이전에 듣지 않은 강의이면 수강 혹은 드랍 선택
        case SMMNODE_TYPE_LECTURE:
            if ((gradeObj = findGrade(player, name)) != NULL)
            {
                printf("  => already took %s (grade : %s)\n",
                       name, smmObj_getGradeName(smmObj_getObjectGrade(gradeObj)));
            }
            else if (cur_player[player].energy < energy)
            {
                printf("  => not enough energy to take %s (need %i, have %i)\n",
                       name, energy, cur_player[player].energy);
            }
            else
            {
                do
                {
                    printf("  => take %s? (credit %i, energy -%i) [1: take, 0: drop] : ", name, credit, energy);
                    if (scanf("%d", &answer) != 1)
                        answer = feof(stdin) ? 0 : -1;     // 입력이 끝났으면 드랍 처리
                    flushLine();
                }
                while (answer != 0 && answer != 1);

                if (answer == 1)
                {
                    grade = takeLecture(player, name, credit);
                    cur_player[player].accumCredit += credit;
                    cur_player[player].energy      -= energy;
                    printf("  => took %s! grade %s, credit +%i, energy -%i\n",
                           name, smmObj_getGradeName(grade), credit, energy);

                    if (cur_player[player].accumCredit >= GRADUATE_CREDIT)
                        printf("  => %s has enough credits (%i/%i)! go back home to graduate\n",
                               cur_player[player].name, cur_player[player].accumCredit, GRADUATE_CREDIT);
                }
                else
                {
                    printf("  => dropped %s\n", name);
                }
            }
            break;

        // 식당 : 보충 에너지만큼 에너지 증가
        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += energy;
            printf("  => ate a meal! energy +%i\n", energy);
            break;

        // 실험실 : 실험중 상태면 주사위를 굴려 기준값 이상이면 실험 종료, 아니면 머무름
        //          (시도마다 소요 에너지만큼 소모, 음수 가능)
        //          실험중이 아니면 그냥 머무름 (실험실에 머무른다고 실험중이 되지는 않음)
        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].flag_experiment == 1)
            {
                printf("  => experiment in progress! (success if die >= %i)\n", cur_player[player].exp_threshold);
                die_result = rolldie(player);
                cur_player[player].energy -= energy;
                printf("  => die result : %i, energy -%i\n", die_result, energy);

                if (die_result >= cur_player[player].exp_threshold)
                {
                    cur_player[player].flag_experiment = 0;
                    printf("  => experiment succeeded! %s can move from the next turn\n", cur_player[player].name);
                }
                else
                {
                    printf("  => experiment failed... %s stays in the laboratory\n", cur_player[player].name);
                }
            }
            else
            {
                printf("  => just visiting the laboratory\n");
            }
            break;

        // 집 : 에너지 보충은 지나가는 순간 goForward에서 처리
        case SMMNODE_TYPE_HOME:
            printf("  => welcome home!\n");
            break;

        // 실험 : 실험중 상태로 전환, 실험 성공 기준값을 주사위 눈 범위에서 랜덤 지정, 실험실로 이동
        case SMMNODE_TYPE_GOTOLAB:
            if (lab_pos < 0)
            {
                printf("  => there is no laboratory on the board!\n");
                break;
            }
            cur_player[player].flag_experiment = 1;
            cur_player[player].exp_threshold   = rand()%MAX_DIE + 1;
            cur_player[player].position        = lab_pos;
            printf("  => experiment time! %s goes to %s (success threshold : %i)\n",
                   cur_player[player].name,
                   smmObj_getObjectName(smmdb_getData(LISTNO_NODE, lab_pos)),
                   cur_player[player].exp_threshold);
            break;

        // 보충 찬스 : 음식카드를 한 장 랜덤으로 골라 보충 에너지만큼 에너지 증가
        case SMMNODE_TYPE_FOODCHANCE:
            if (food_nr <= 0)
            {
                printf("  => there is no food card!\n");
                break;
            }
            cardObj = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            cur_player[player].energy += smmObj_getObjectEnergy(cardObj);
            printf("  => food chance! %s picked [%s] : energy +%i\n",
                   cur_player[player].name, smmObj_getObjectName(cardObj), smmObj_getObjectEnergy(cardObj));
            break;

        // 축제 : 축제카드를 한 장 랜덤으로 골라 미션 수행
        case SMMNODE_TYPE_FESTIVAL:
            if (festival_nr <= 0)
            {
                printf("  => there is no festival card!\n");
                break;
            }
            cardObj = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            printf("  => festival! %s's mission : [%s]\n",
                   cur_player[player].name, smmObj_getObjectName(cardObj));
            printf("     Press Enter after completing the mission: ");
            flushLine();
            printf("  => mission complete!\n");
            break;

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;
    void* obj;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    lab_pos = -1;

    srand((unsigned)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set : 노드 구조체 생성 후 LISTNO_NODE 리스트에 저장
        obj = smmObj_genObject(name, SMMNODE_OBJTYPE_BOARD, type, credit, energy, 0);
        if (obj == NULL || smmdb_addTail(LISTNO_NODE, obj) != 0)
        {
            printf("[ERROR] failed to store the board node %s\n", name);
            continue;
        }
        if (type == SMMNODE_TYPE_LABORATORY && lab_pos < 0)
            lab_pos = board_nr;     // 실험 노드에서 이동할 실험실 위치 기억
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] there is no board node in %s\n", BOARDFILEPATH);
        return -1;
    }

    for (i = 0; i < board_nr; i++)
    {
        obj = smmdb_getData(LISTNO_NODE, i);
        printf("node %2i : %-16s type %i (%-8s) credit %2i, energy %2i\n",
               i, smmObj_getObjectName(obj),
               smmObj_getObjectType(obj), smmObj_getTypeName(smmObj_getObjectType(obj)),
               smmObj_getObjectCredit(obj), smmObj_getObjectEnergy(obj));
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set : 음식카드 구조체 생성 후 LISTNO_FOODCARD 리스트에 저장
        obj = smmObj_genObject(name, SMMNODE_OBJTYPE_FOOD, 0, 0, energy, 0);
        if (obj == NULL || smmdb_addTail(LISTNO_FOODCARD, obj) != 0)
        {
            printf("[ERROR] failed to store the food card %s\n", name);
            continue;
        }
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);

    for (i = 0; i < food_nr; i++)
    {
        obj = smmdb_getData(LISTNO_FOODCARD, i);
        printf("food %2i : %-16s energy %i\n", i, smmObj_getObjectName(obj), smmObj_getObjectEnergy(obj));
    }



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%s", name) == 1) //read a festival card string
    {
        //store the parameter set : 축제카드 구조체 생성 후 LISTNO_FESTCARD 리스트에 저장
        obj = smmObj_genObject(name, SMMNODE_OBJTYPE_FEST, 0, 0, 0, 0);
        if (obj == NULL || smmdb_addTail(LISTNO_FESTCARD, obj) != 0)
        {
            printf("[ERROR] failed to store the festival card %s\n", name);
            continue;
        }
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    for (i = 0; i < festival_nr; i++)
    {
        obj = smmdb_getData(LISTNO_FESTCARD, i);
        printf("fest %2i : %s\n", i, smmObj_getObjectName(obj));
    }



    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\nInput player number (1 ~ %i) : ", MAX_PLAYER);
        if (scanf("%d", &player_nr) != 1)
        {
            if (feof(stdin))
                return -1;
            player_nr = 0;
        }
        flushLine();
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    // 입력받은 플레이어 수만큼 플레이어 구조체를 동적 할당
    cur_player = (player_t*)malloc(player_nr * sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate memory for players\n");
        return -1;
    }

    // 초기 에너지 = 집(첫번째 노드)의 보충 에너지
    obj = smmdb_getData(LISTNO_NODE, 0);
    generatePlayers(player_nr, smmObj_getObjectEnergy(obj));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n[%s's turn]", cur_player[turn].name);

        if (cur_player[turn].flag_experiment == 1)
        {
            // 실험중 : 이동하지 않고 실험실에서 실험 시도
            printf("\n");
            actionNode(turn);
        }
        else
        {
            //4-2. die rolling (if not in experiment)
            die_result = rolldie(turn);
            printf("  => die result : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);

            // 졸업 학점을 채우고 집으로 이동 → 게임 즉시 종료
            if (cur_player[turn].flag_graduate == 1)
                break;

            //4-4. take action at the destination node of the board
            actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    // 게임 종료 : 졸업한 플레이어가 수강한 강의의 이름, 학점, 성적 출력
    printf("\n*** %s graduated with %i credits! GAME OVER ***\n",
           cur_player[turn].name, cur_player[turn].accumCredit);
    printGrades(turn);

    free(cur_player);

    return 0;
}
