#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>

typedef struct {
    void (*pTask)(void);
    uint32_t Delay;
    uint32_t Period;
    uint8_t  RunMe;
    uint32_t TaskID;
} sTask;

#define SCH_MAX_TASKS   40
#define NO_TASK_ID      0

extern sTask SCH_tasks_G[SCH_MAX_TASKS];

#define ERROR_SCH_TOO_MANY_TASKS       1
#define ERROR_SCH_CANNOT_DELETE_TASK   2

#define RETURN_NORMAL   0
#define RETURN_ERROR    1

//#define SCH_REPORT_ERRORS

extern unsigned char Error_code_G;
//funcs
void     SCH_Init(void);
void     SCH_Update(void);
void     SCH_Dispatch_Tasks(void);
uint32_t SCH_Add_Task(void (*pFunction)(), uint32_t DELAY, uint32_t PERIOD);
//additional funcs
uint8_t  SCH_Delete_Task(uint32_t taskID);
void     SCH_Go_To_Sleep(void);
void     SCH_Report_Status(void);
uint32_t get_time(void);

#endif /* INC_SCHEDULER_H_ */
