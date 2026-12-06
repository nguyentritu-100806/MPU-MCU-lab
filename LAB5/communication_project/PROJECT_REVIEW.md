# Review & Hướng Dẫn Trình Bày Project: UART Communication FSM (STM32F1)

Tài liệu này tổng hợp kiến trúc, luồng chạy chi tiết của từng module và kịch bản trình bày ngắn gọn để bạn báo cáo với giảng viên.

---

## 1. Tổng quan hệ thống (System Overview)

- **Vi điều khiển & Ngoại vi (`Core/Src/main.c`, `Core/Inc/main.h`):**
  - **Clock:** HSI (mặc định 8 MHz, không dùng PLL), `SysTick` tạo ngắt mỗi **1 ms** (`HAL_IncTick()` trong `Core/Src/stm32f1xx_it.c`) để cung cấp `HAL_GetTick()`.
  - **USART2 (`MX_USART2_UART_Init`):** Baudrate `9600`, `8N1`, chế độ `TX_RX`, bật ngắt nhận (`USART2_IRQHandler`).
  - **ADC1 (`MX_ADC1_Init`):** Kênh `ADC_CHANNEL_0` (`PA0`), `ContinuousConvMode = ENABLE`, kích hoạt bằng phần mềm (`ADC_SOFTWARE_START`), căn lề phải (`DATAALIGN_RIGHT`).
  - **GPIO (`MX_GPIO_Init`):** Chân `PA5` (`LED_Pin`) cấu hình Output Push-Pull dùng làm đèn LED heartbeat.

- **Giao thức giao tiếp (Protocol):**
  - PC/Terminal gửi lệnh `!RST#` $\rightarrow$ STM32 đọc ADC và phản hồi `!ADC=<value>#\r\n`.
  - Nếu sau **3000 ms** (`ACK_TIMEOUT_MS`) STM32 chưa nhận được `!OK#`, STM32 **gửi lại đúng gói tin ADC cũ**.
  - Khi nhận được `!OK#` $\rightarrow$ STM32 dừng timer và quay về trạng thái chờ (`IDLE`).

---

## 2. Kiến trúc & Luồng dữ liệu tổng thể (Architecture & Data Flow)

Chương trình thiết kế theo mô hình **Superloop bất đồng bộ (non-blocking)** kết hợp **ngắt UART (Interrupt)** và **2 Máy trạng thái hữu hạn (FSM)** tách biệt:

```mermaid
flowchart LR
    RX["USART2 RX Interrupt<br/>(HAL_UART_RxCpltCallback)"] -->|"uart_buffer_push(byte)"| RB["Ring Buffer<br/>(uart_buffer.c, 30 bytes)"]
    RB -->|"uart_buffer_pop(&data)"| CP["Command Parser FSM<br/>(command_parser.c)"]
    CP -->|"command_flag = 1<br/>command_data = CMD_RST / CMD_OK"| UC["UART Comm FSM<br/>(uart_communication.c)"]
    ADC["Sensor / ADC1<br/>(sensor.c)"] -->|"sensor_read()"| UC
    ST["Software Timer<br/>(software_timer.c)"] <-->|"setTimer(3000) / timer_flag"| UC
    UC -->|"HAL_UART_Transmit<br/>!ADC=xxx#"| TX["USART2 TX"]
    LED["LED Heartbeat<br/>(led.c, PA5 500ms)"]
```

### Thứ tự khởi tạo và vòng lặp `while (1)` trong `main.c`:
1. **Khởi tạo (`main.c:115-123`):**
   - `sensor_init()` $\rightarrow$ Hiệu chuẩn ADC (`HAL_ADCEx_Calibration_Start`).
   - `uart_buffer_init()` $\rightarrow$ Đặt `head = 0, tail = 0`.
   - `uart_communication_init()` $\rightarrow$ Đưa FSM truyền thông về `IDLE`, dừng timer.
   - `HAL_UART_Receive_IT(&huart2, &temp, 1)` $\rightarrow$ Kích hoạt nhận ngắt 1 byte đầu tiên.
   - `command_parser_init()` $\rightarrow$ Đưa FSM phân tích lệnh về `WAIT_START`.
   - `led_init()` $\rightarrow$ Tắt LED `PA5` và lưu mốc thời gian đầu.
2. **Vòng lặp chính (`main.c:127-137`):** Chạy liên tục 4 tác vụ không chặn (non-blocking):
   - `timerRun()` — cập nhật cờ timeout `timer_flag`.
   - `command_parser_fsm()` — đọc từng byte từ ring buffer để bắt khung `! ... #`.
   - `uart_communication_fsm()` — xử lý logic gửi ADC, chờ ACK và gửi lại khi timeout.
   - `led_run()` — chớp tắt LED `PA5` mỗi `500 ms` (`LED_PERIOD_MS`) để báo MCU đang chạy bình thường.

---

## 3. Chi tiết từng Module & Máy trạng thái (FSM)

### 3.1. UART Interrupt & Ring Buffer (`main.c`, `uart_buffer.c`)
- **Trong ngắt (`HAL_UART_RxCpltCallback` ở `main.c:72-80`):**
  - Mỗi khi nhận 1 byte vào biến `temp`, đẩy ngay vào hàng đợi vòng bằng `uart_buffer_push(temp)`.
  - Gọi lại `HAL_UART_Receive_IT(&huart2, &temp, 1)` để tiếp tục nhận byte kế tiếp.
- **Ring Buffer (`uart_buffer.c`):**
  - Kích thước mảng `MAX_BUFFER_SIZE = 30` (chứa tối đa 29 byte hữu ích vì điều kiện đầy là `(head + 1) % 30 == tail`).
  - `uart_buffer_push`: ghi vào `head`, tăng `head` (nếu đầy thì bỏ qua byte mới).
  - `uart_buffer_pop`: lấy 1 byte từ `tail` theo thứ tự FIFO; trả về `1` nếu có dữ liệu, `0` nếu rỗng.

### 3.2. Command Parser FSM (`command_parser.c`)
Nhiệm vụ: Tách chuỗi nằm giữa ký tự bắt đầu `'!'` và ký tự kết thúc `'#'`.

- **Bảo vệ đồng bộ:** Đầu hàm `command_parser_fsm()` kiểm tra nếu `command_flag == 1` thì `return` ngay (chờ `uart_communication_fsm` xử lý xong lệnh trước rồi mới đọc tiếp từ buffer).
- **2 trạng thái:**

```mermaid
stateDiagram-v2
    [*] --> WAIT_START
    WAIT_START --> RECEIVE_DATA : "data == '!'\n(command_index = 0)"
    RECEIVE_DATA --> RECEIVE_DATA : "data == '!'\n(reset command_index = 0)"
    RECEIVE_DATA --> RECEIVE_DATA : "ký tự thường & chưa tràn\n(lưu vào command_buffer)"
    RECEIVE_DATA --> WAIT_START : "data == '#'\n(so sánh RST / OK -> bật command_flag = 1)"
    RECEIVE_DATA --> WAIT_START : "tràn buffer (index >= 9)\n(hủy khung lỗi)"
```

- Khi gặp `'#'`:
  - Gắn ký tự kết thúc chuỗi `'\0'`.
  - Nếu là `"RST"` $\rightarrow$ `command_data = CMD_RST`, `command_flag = 1`.
  - Nếu là `"OK"` $\rightarrow$ `command_data = CMD_OK`, `command_flag = 1`.
  - Nếu là chuỗi khác $\rightarrow$ không bật `command_flag`, quay về `WAIT_START`.

### 3.3. UART Communication FSM (`uart_communication.c`)
Nhiệm vụ: Điều phối quy trình đọc cảm biến, gửi gói tin và cơ chế timeout/retransmit.

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> SEND_DATA : "command_flag == 1 &&\ncommand_data == CMD_RST"
    SEND_DATA --> WAIT_ACK : "create_packet() + send_packet() == HAL_OK\nsetTimer(3000)"
    SEND_DATA --> IDLE : "send_packet() lỗi"
    WAIT_ACK --> WAIT_ACK : "timer_flag == 1 (hết 3s)\nsend_packet() lại gói cũ + setTimer(3000)"
    WAIT_ACK --> IDLE : "command_flag == 1 &&\ncommand_data == CMD_OK\nstopTimer()"
```

- **Trạng thái `IDLE`:** Chờ `command_flag == 1`. Khi có lệnh, gửi `"\r\n"` xuống dòng cho terminal dễ nhìn; nếu là `CMD_RST` thì chuyển sang `SEND_DATA`, sau đó xóa `command_flag = 0` và `command_data = CMD_NONE`.
- **Trạng thái `SEND_DATA`:**
  - `create_packet()`: gọi `sensor_read()` lấy giá trị ADC và đóng gói chuỗi `"!ADC=%lu#\r\n"` vào `tx_buffer`.
  - `send_packet()`: truyền `tx_buffer` qua `HAL_UART_Transmit`. Nếu thành công (`HAL_OK`), bật timer `3000 ms` (`setTimer(ACK_TIMEOUT_MS)`) và chuyển sang `WAIT_ACK`.
- **Trạng thái `WAIT_ACK`:**
  - Nếu nhận được `CMD_OK` $\rightarrow$ `stopTimer()` và quay về `IDLE`.
  - Nếu chưa nhận được `CMD_OK` và `timer_flag == 1` $\rightarrow$ gọi lại `send_packet()` (gửi lại **đúng gói `tx_buffer` đã tạo trước đó**, không đọc lại ADC) và `setTimer(ACK_TIMEOUT_MS)` để đếm lại 3 giây.

### 3.4. Software Timer (`software_timer.c`), Sensor (`sensor.c`), LED (`led.c`)
- **Software Timer:** Dùng `HAL_GetTick()` kiểm tra điều kiện `HAL_GetTick() - start_time >= timer_duration`. Phép trừ số nguyên không dấu (`uint32_t`) giúp an toàn khi biến tick bị tràn.
- **Sensor (`sensor.c`):** `sensor_read()` gọi `HAL_ADC_Start`, `HAL_ADC_PollForConversion` (timeout 10 ms), `HAL_ADC_GetValue`, rồi `HAL_ADC_Stop`.
- **LED (`led.c`):** Kiểm tra `HAL_GetTick() - last_toggle >= 500` để đảo trạng thái chân `PA5`.

---

## 4. Kịch bản luồng chạy thực tế (Sequence Diagram)

Dùng sơ đồ này để mô tả trực tiếp với giảng viên khi chạy demo:

```mermaid
sequenceDiagram
    participant PC as PC / Terminal
    participant ISR as UART RX ISR + Buffer
    participant Parser as command_parser_fsm
    participant Comm as uart_communication_fsm
    participant Timer as software_timer

    PC->>ISR: Gửi "!RST#"
    ISR->>Parser: Pop từng byte '!', 'R', 'S', 'T', '#'
    Parser->>Comm: command_flag = 1, command_data = CMD_RST
    Comm->>Comm: IDLE -> SEND_DATA (đọc ADC, tạo "!ADC=1234#")
    Comm->>PC: Gửi "!ADC=1234#\r\n"
    Comm->>Timer: setTimer(3000) & chuyển sang WAIT_ACK

    Note over PC,Timer: Trường hợp 1: Quá 3 giây PC chưa gửi "!OK#"
    Timer-->>Comm: timer_flag = 1
    Comm->>PC: Gửi lại "!ADC=1234#\r\n" (gói cũ)
    Comm->>Timer: setTimer(3000)

    Note over PC,Timer: Trường hợp 2: PC gửi "!OK#"
    PC->>ISR: Gửi "!OK#"
    ISR->>Parser: Parse xong "!OK#"
    Parser->>Comm: command_flag = 1, command_data = CMD_OK
    Comm->>Timer: stopTimer()
    Comm->>Comm: WAIT_ACK -> IDLE
```

---

## 5. Gợi ý cách trình bày 2–3 phút với giảng viên

1. **Mở đầu (Mục tiêu bài Lab):**
   - *"Em xây dựng hệ thống giao tiếp UART trên STM32F1 để đọc giá trị ADC từ kênh PA0 theo yêu cầu từ máy tính, có cơ chế xác nhận ACK và tự động gửi lại sau 3 giây nếu mất gói."*
2. **Kiến trúc tổng thể (Điểm cộng thiết kế):**
   - *"Toàn bộ hệ thống chạy theo mô hình non-blocking superloop trong `while(1)`, không dùng `HAL_Delay()`. Em tách riêng phần thu byte bằng ngắt (`HAL_UART_RxCpltCallback`) đẩy vào Ring Buffer, phần tách khung lệnh (`command_parser_fsm`), và phần xử lý giao thức (`uart_communication_fsm`). Ngoài ra có LED PA5 nhấp nháy mỗi 500 ms để chứng minh CPU không bị treo hay chặn."*
3. **Trình bày luồng chạy chính (vừa chỉ code vừa nói):**
   - *"Khi PC gửi `!RST#`, ngắt UART đẩy từng byte vào `uart_buffer`. `command_parser_fsm` đợi ký tự `'!'`, gom đến `'#'` rồi bật `command_flag = 1` với `CMD_RST`."*
   - *"Bên `uart_communication_fsm`, từ `IDLE` nhận `CMD_RST` sẽ chuyển sang `SEND_DATA` để gọi `sensor_read()` đọc ADC1, đóng gói `!ADC=...#` gửi lên UART, đồng thời gọi `setTimer(3000)` và sang `WAIT_ACK`."*
   - *"Ở `WAIT_ACK`, nếu quá 3 giây `timer_flag == 1` mà chưa có `!OK#`, hệ thống gửi lại đúng `tx_buffer` cũ và reset timer 3 giây. Khi nhận `!OK#`, `stopTimer()` được gọi và FSM quay về `IDLE`."*

---

## 6. Một số câu hỏi giảng viên hay hỏi & cách trả lời

1. **Tại sao phải dùng Ring Buffer + Ngắt UART mà không dùng `HAL_UART_Receive` trực tiếp trong `while(1)`?**
   - *Trả lời:* `HAL_UART_Receive` là hàm blocking hoặc dễ làm mất byte nếu CPU đang bận truyền `HAL_UART_Transmit` hoặc xử lý việc khác. Dùng ngắt nhận từng byte đẩy vào Ring Buffer giúp không bị rớt dữ liệu và tách biệt tốc độ nhận với tốc độ xử lý của `while(1)`.
2. **Tại sao khi timeout ở `WAIT_ACK` lại gọi `send_packet()` mà không gọi `create_packet()`?**
   - *Trả lời:* Theo đúng yêu cầu giao thức truyền lại (retransmission), khi chưa nhận được ACK thì phải gửi lại **chính gói dữ liệu cũ** đã gửi trước đó để đảm bảo tính nhất quán, không đọc giá trị ADC mới cho đến khi có `!RST#` tiếp theo.
3. **Tại sao trong `command_parser_fsm()` lại kiểm tra `if (command_flag == 1) return;` ở đầu hàm?**
   - *Trả lời:* Để tránh ghi đè `command_data` nếu lệnh trước đó chưa kịp được `uart_communication_fsm()` tiêu thụ; các byte mới đến vẫn nằm an toàn trong Ring Buffer chờ lượt xử lý sau.
4. **Điểm nhỏ trong code cần biết nếu giảng viên soi kỹ:**
   - Trong `Core/Src/main.c` (dòng 56–58) có khai báo các biến `ADC_value`, `received_data`, `str` hiện không dùng tới (vì `uart_communication.c` dùng biến `static` riêng).
   - Lệnh `setTimer(3000)` ở `main.c` dòng 122 không ảnh hưởng luồng chạy vì ở trạng thái `IDLE` hệ thống không kiểm tra `timer_flag`, và khi vào `SEND_DATA` timer sẽ được đặt lại bằng `setTimer(ACK_TIMEOUT_MS)`.
