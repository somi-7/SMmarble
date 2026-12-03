//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
typedef enum smmNode {
    SMMNODE_TYPE_LECTURE = 0,       // 강의
    SMMNODE_TYPE_RESTAURANT,        // 식당
    SMMNODE_TYPE_LABORATORY,        // 실험실
    SMMNODE_TYPE_HOME,              // 집
    SMMNODE_TYPE_GOTOLAB,           // 실험 (실험실로 이동)
    SMMNODE_TYPE_FOODCHANCE,        // 보충 찬스
    SMMNODE_TYPE_FESTIVAL           // 축제
} smmNode_e;


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum smmGrade {
    SMMGRADE_AP = 0,
    SMMGRADE_A0,
    SMMGRADE_AM,
    SMMGRADE_BP,
    SMMGRADE_B0,
    SMMGRADE_BM,
    SMMGRADE_CP,
    SMMGRADE_C0,
    SMMGRADE_CM
} smmGrade_e;



#define SMMGRADE_NUM    (SMMGRADE_CM + 1)   // 성적 종류 개수 (9)


// 0. 객체의 유형 : 하나의 구조체로 노드, 수강 이력(성적), 음식카드, 축제카드를 모두 표현하기 위해 구분
typedef enum smmObjType {
    SMMNODE_OBJTYPE_BOARD = 0,      // 보드칸 (노드)
    SMMNODE_OBJTYPE_GRADE,          // 수강 이력 (성적)
    SMMNODE_OBJTYPE_FOOD,           // 음식카드 (이름, 보충 에너지)
    SMMNODE_OBJTYPE_FEST            // 축제카드 (미션 문자열)
} smmObjType_e;


// ---------------------------------------------------------------------
// [기존] 노드 번호(int)로 전역 배열에 접근하던 함수들
//
// int   smmObj_genNode(char* name, int type, int credit, int energy);
// int   smmObj_getNodeNum(void);
// char* smmObj_getNodeName(int node_nr);
// int   smmObj_getNodeType(int node_nr);
// int   smmObj_getNodeCredit(int node_nr);
// int   smmObj_getNodeEnergy(int node_nr);
// ---------------------------------------------------------------------

// 1. object generation : 구조체를 동적 할당하고 void 포인터로 반환
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

// 2. member retrieving : 구조체 포인터(void*)를 입력받아 멤버 반환
char*      smmObj_getObjectName(void* obj);
int        smmObj_getObjectObjType(void* obj);
int        smmObj_getObjectType(void* obj);
int        smmObj_getObjectCredit(void* obj);
int        smmObj_getObjectEnergy(void* obj);
smmGrade_e smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradePoint(smmGrade_e grade);     // 성적 → 평점 (4.3 만점)



#endif /* smm_object_h */
