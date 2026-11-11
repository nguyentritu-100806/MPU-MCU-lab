#include "main.h"
#include "scheduler.h"

sTask SCH_tasks_G[SCH_MAX_TASKS]; //mảng các task
unsigned char Error_code_G = 0; //biến lưu mã lỗi

static uint8_t  SCH_task_count = 0;   // hiện có bao nhiêu task trong mảng
static uint32_t SCH_next_id    = 1;   // ID sẽ cấp cho task tiếp theo: 1, 2, 3...
//volatile biến bị ngắt thay đổi
static volatile uint32_t SCH_ticks = 0;// tổng số tick từ lúc bắt đầu, dùng cho get_time()

// Private helper functions


//hàm phụ đặt cờ cho [0], task đầu tiên đến hạn rồi thì set cờ RunMe để dispatcher biết task này cần chạy
static void SCH_Check_First_Task(void) {
    if (SCH_task_count > 0 && SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }
}

// hàm tìm đúng vị trí, dịch mảng sang phải rồi chèn task vào, có hai chỗ cần chèn task là SCH_Add_Task, khi thêm task mới.
// và SCH_Dispatch_Tasks khi một task tuần hoàn vừa chạy xong và phải chèn lại với Delay = Period.
static void SCH_Insert_Task(sTask newTask) { //truyền tham trị, lấy bản sao task cần chèn
	uint8_t index = 0; //vị trí sẽ chèn
	uint8_t i; //biến đếm dùng trong dịch mảng

	//tìm vị trí
	while (index < SCH_task_count && //dừng khi đã đi hết các task đang có
		  (SCH_tasks_G[index].Delay < newTask.Delay || //task ở vị trí index đến hạn trước task mới -> bỏ qua và đi tiếp
		  (SCH_tasks_G[index].Delay == newTask.Delay && //hai task đến hạn cùng lúc và task được thêm vào trước có ID nhỏ hơn
		   SCH_tasks_G[index].TaskID < newTask.TaskID))) {
		newTask.Delay -= SCH_tasks_G[index].Delay;
		index++;
	}

	//dịch các task phía sau sang phải, đi từ cuối mảng ngược về index, chép mỗi phần tử sang ô bên phải
	for (i = SCH_task_count; i > index; i--) {
		SCH_tasks_G[i] = SCH_tasks_G[i - 1];
	}

	//đặt task mới vào vị trí index
	newTask.RunMe = 0;
	SCH_tasks_G[index] = newTask;
	SCH_task_count++;

	//sửa lại delay của task ngay sau nó
	if (index + 1 < SCH_task_count) {
		SCH_tasks_G[index + 1].Delay -= newTask.Delay;
	}

	SCH_Check_First_Task();//nếu task mới được chèn vào vị trí [0] với delay=0->bật RunMe và chạy ngay ở lần dispatch tới
}

// hàm remove task ở vị trí index trong mảng đã được sorted
static void SCH_Remove_Task(uint8_t index) {
    uint8_t i;

    // task kế tiếp sẽ nhận delay của task bị removed (nếu có task kế tiếp sau task bị remove)
    if (index + 1 < SCH_task_count) {
        SCH_tasks_G[index + 1].Delay += SCH_tasks_G[index].Delay;
    }

    // dịch các task sau task bị xoá sang trái 1 đơn vị
    for (i = index; i + 1 < SCH_task_count; i++) {
        SCH_tasks_G[i] = SCH_tasks_G[i + 1];
    }

    // xoá slot cuối sau khi dịch
    SCH_task_count--;
    SCH_tasks_G[SCH_task_count].pTask  = 0x0000;
    SCH_tasks_G[SCH_task_count].Delay  = 0;
    SCH_tasks_G[SCH_task_count].Period = 0;
    SCH_tasks_G[SCH_task_count].RunMe  = 0;
    SCH_tasks_G[SCH_task_count].TaskID = NO_TASK_ID;

    SCH_Check_First_Task(); //trường hợp xoá tại vị trí [0] và task mới lên có delay=0 -> bật RunMe cho task đó
}

//hàm khởi tạo, timer được khởi động trong main.c
void SCH_Init(void) {
    unsigned char i;
    for (i = 0; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask  = 0x0000;
        SCH_tasks_G[i].Delay  = 0;
        SCH_tasks_G[i].Period = 0;
        SCH_tasks_G[i].RunMe  = 0;
        SCH_tasks_G[i].TaskID = NO_TASK_ID;
    }
    SCH_task_count = 0;
    SCH_next_id = 1;
    SCH_ticks = 0;
    // reset lại biến mã lỗi
    Error_code_G = 0;
}


//hàm update gọi mỗi 10ms,
void SCH_Update(void) {
    SCH_ticks++;

    //nếu có task tại vị trí [0] và Delay chưa trừ về 0 thì trừ 1
    if (SCH_tasks_G[0].pTask && SCH_tasks_G[0].Delay > 0) {
        SCH_tasks_G[0].Delay -= 1;
        if (SCH_tasks_G[0].Delay == 0) { //sau khi trừ mà bằng 0 luôn thì bật cờ RunMe
            SCH_tasks_G[0].RunMe = 1;
        }
    }
}

//hàm thêm task, trả về ID
uint32_t SCH_Add_Task(void (*pFunction)(), uint32_t DELAY, uint32_t PERIOD) {

    sTask newTask; //biến tạm để chuẩn bị thông tin task

    //nếu mảng đã đầy 40 task: ghi mã lỗi và trả về NO_TASK_ID
    if (SCH_task_count == SCH_MAX_TASKS) {
        Error_code_G = ERROR_SCH_TOO_MANY_TASKS;
        return NO_TASK_ID;
    }

    newTask.pTask  = pFunction;
    newTask.Delay  = DELAY;
    newTask.Period = PERIOD;
    newTask.RunMe  = 0;
    newTask.TaskID = SCH_next_id++;

    //tắt ngắt trong lúc chèn, nếu đang dịch mảng dở dang mà ngắt xảy ra, SCH_Update có thể giảm Delay của một phần tử đang bị di chuyển
    // và dữ liệu sẽ sai
    __disable_irq();
    SCH_Insert_Task(newTask);
    __enable_irq();

    //trả về ID của task (dùng để xoá task)
    return newTask.TaskID;
}

//hàm dispatch duy nhất trong loop để xử lý task
void SCH_Dispatch_Tasks(void) {
    sTask task; //biến tạm để giữ bản sao của task sắp chạy

    //chạy hết các task tới hạn
    while (SCH_tasks_G[0].pTask && SCH_tasks_G[0].RunMe > 0) {

        __disable_irq(); //sửa mảng nên tắt ngắt để tránh lỗi
        task = SCH_tasks_G[0];//chép task[0] ra trước vì ngay sau đó sẽ xoá [0] để thay bằng task khác
        SCH_Remove_Task(0);

        if (task.Period > 0) { //nếu task tuần hoàn, tức chạy lại sau Period tick,
            task.Delay = task.Period;
            SCH_Insert_Task(task);
        }
        __enable_irq();

        (*task.pTask)();    //chạy task
    }

    //báo lỗi (nếu bật) rồi cho CPU ngủ
    SCH_Report_Status();
    SCH_Go_To_Sleep();
}

//hàm xóa task theo ID
uint8_t SCH_Delete_Task(uint32_t taskID) {
    uint8_t index;

    //duyệt các task đang có để tìm task có ID cần xóa
    for (index = 0; index < SCH_task_count; index++) {
        if (SCH_tasks_G[index].TaskID == taskID) {//tìm thấy thì tắt ngắt, xóa task, bật ngắt và return 0
            __disable_irq();
            SCH_Remove_Task(index);
            __enable_irq();
            return RETURN_NORMAL;
        }
    }

    //đi hết mảng mà không thấy ID đó thì báo lỗi, return 1
    Error_code_G = ERROR_SCH_CANNOT_DELETE_TASK;
    // ... also return an error code
    return RETURN_ERROR;
}


// SCH_Go_To_Sleep(): tuỳ chọn
void SCH_Go_To_Sleep(void) {
    // todo: Optional
}


// SCH_Report_Status()
void SCH_Report_Status(void) {
#ifdef SCH_REPORT_ERRORS
    static unsigned char Last_error_code_G = 0; //mã lỗi ở lần kiểm tra trước, dùng để phát hiện lỗi mới
    static uint32_t Error_tick_count_G = 0; //bộ đếm ngược thời gian giữ lỗi

    if (Error_code_G != Last_error_code_G) { //nếu mã lỗi thay đổi (có lỗi mới) thì hiển thị lỗi, ghi nhớ mã lỗi và bắt đầu đếm ngược 60000 lần.
        // Display Error_code_G here (LEDs / UART)
        Last_error_code_G = Error_code_G;
        if (Error_code_G != 0) {
            Error_tick_count_G = 60000;
        } else {
            Error_tick_count_G = 0;
        }
    } else { //không có lỗi mới thì đếm ngược, về 0 rồi thì xoá lỗi
        if (Error_tick_count_G != 0) {
            if (--Error_tick_count_G == 0) {
                Error_code_G = 0;   // Reset error code
            }
        }
    }
#endif
}

//hàm trả về số ms kể từ lúc bắt đầu, số tick x 10 (chu kỳ ngắt)
uint32_t get_time(void) {
    return SCH_ticks * 10;
}
