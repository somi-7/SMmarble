//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


// ---------------------------------------------------------------------
// [기존] 노드의 속성을 각각의 배열로 따로 관리하던 방식
//
// static char smmObj_name[MAX_NODE][MAX_CHARNAME];
// static int  smmObj_type[MAX_NODE];
// static int  smmObj_credit[MAX_NODE];
// static int  smmObj_energy[MAX_NODE];
// static int  smmObj_noNode = 0;
// ---------------------------------------------------------------------

// ---------------------------------------------------------------------
// [12주차] 구조체 배열(전역 변수)로 관리하던 방식
//
// typedef struct smmObject {
//     char      name[MAX_CHARNAME];
//     smmNode_e type;
//     int       credit;
//     int       energy;
// } smmObject_t;
//
// static smmObject_t smm_node[MAX_NODE];
// static int smmObj_noNode = 0;
// ---------------------------------------------------------------------

// 0. 구조체 저장 형태 변형 (노드, 수강 이력, 음식카드, 축제카드를 모두 이 구조체 하나로 표현)
//    - 전역 배열(smm_node)과 노드 개수 변수는 삭제 → 구조체는 malloc으로 만들고 linked list에 저장
//    - 구조체 형식 이름 변경 : smmObject_t → smm_object_t
//    - 객체 유형(objType) 멤버 추가 : 노드 / 수강 이력 / 음식카드 / 축제카드 구분
//    - 성적(grade) 멤버 추가
typedef struct smm_object {
    char         name[MAX_CHARNAME];    // 노드 이름 / 강의 이름(성적) / 음식 이름 / 축제 미션
    smmObjType_e objType;               // 객체 유형 (노드, 성적, 음식카드, 축제카드)
    smmNode_e    type;                  // 보드칸 유형 (강의, 식당, ...)
    int          credit;                // 학점
    int          energy;                // 소요/보충 에너지 (노드, 음식카드)
    smmGrade_e   grade;                 // 성적 (성적 객체에서만 사용)
} smm_object_t;


// 노드 유형 / 성적 이름 (enum 값 → 문자열)
static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "강의",
    "식당",
    "실험실",
    "집",
    "실험",
    "보충찬스",
    "축제"
};

// 성적별 평점 (4.3 만점) : smmGrade_e 순서와 같음
static float smmGradePoint[MAX_GRADE] = {
    4.3f,   // A+
    4.0f,   // A0
    3.7f,   // A-
    3.3f,   // B+
    3.0f,   // B0
    2.7f,   // B-
    2.3f,   // C+
    2.0f,   // C0
    1.7f    // C-
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};



// 1. smmObj_genNode() → smmObj_genObject()
//    - malloc()으로 구조체 메모리를 동적으로 잡음
//    - 구조체 포인터를 통해 멤버 변수 지정
//    - 구조체 포인터를 void 포인터 형태로 반환
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smm_object_t* ptr;

    ptr = (smm_object_t*)malloc(sizeof(smm_object_t));
    if (ptr == NULL)
        return NULL;            // 할당 실패 : 오류 출력은 main.c에서 (표준 입출력은 main.c에서만 사용)

    strcpy(ptr->name, name);
    ptr->objType = objType;
    ptr->type    = (smmNode_e)type;
    ptr->credit  = credit;
    ptr->energy  = energy;
    ptr->grade   = grade;

    return (void*)ptr;
}



// 2. get 함수들 수정
//    - 함수명 변경 : smmObj_getNodeXxx(int) → smmObj_getObjectXxx(void*)
//    - 입력받은 void 포인터를 구조체 포인터로 형변환 후 멤버 반환
char* smmObj_getObjectName(void* obj)
{
    smm_object_t* ptr = (smm_object_t*)obj;
    return ptr->name;
}

int smmObj_getObjectObjType(void* obj)
{
    smm_object_t* ptr = (smm_object_t*)obj;
    return ptr->objType;
}

int smmObj_getObjectType(void* obj)
{
    smm_object_t* ptr = (smm_object_t*)obj;
    return ptr->type;
}

int smmObj_getObjectCredit(void* obj)
{
    smm_object_t* ptr = (smm_object_t*)obj;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smm_object_t* ptr = (smm_object_t*)obj;
    return ptr->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    smm_object_t* ptr = (smm_object_t*)obj;
    return ptr->grade;
}



//element to string
// (템플릿의 smmObj_getNodeName(smmNode_e type) → 강의안에 맞춰 smmObj_getTypeName 으로 변경)
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "알수없음";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "??";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(smmGrade_e grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return 0.0f;
    return smmGradePoint[grade];
}
