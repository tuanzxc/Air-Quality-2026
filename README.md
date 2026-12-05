# Hệ thống giám sát đa thông số môi trường

## 1\. Giới thiệu

**Hệ thống giám sát đa thông số môi trường** là dự án nghiên cứu, thiết
kế và phát triển thiết bị giám sát chất lượng không khí sử dụng vi điều
khiển ESP32. Hệ thống thu thập, xử lý, lưu trữ và truyền dữ liệu môi
trường lên nền tảng trực tuyến, hướng đến giải pháp có chi phí thấp, khả
năng hoạt động độc lập và sử dụng nguồn năng lượng mặt trời.

## 2\. Chức năng chính

* Thu thập dữ liệu bụi mịn PM2.5 và PM10 từ cảm biến SDS011.
* Đo nhiệt độ và độ ẩm không khí bằng cảm biến DHT11.
* Xử lý dữ liệu và tính toán chỉ số chất lượng không khí (AQI) từ
PM2.5 và PM10.
* Truyền dữ liệu qua Wi-Fi lên Google Sheets.
* Lưu trữ dữ liệu dự phòng trên thẻ nhớ SD.
* Hiển thị và theo dõi dữ liệu môi trường thông qua giao diện trực
tuyến.
* Sử dụng pin Lithium-ion 18650 kết hợp hệ thống sạc năng lượng mặt
trời.

## 3\. Phần cứng sử dụng

Thành phần                     Chức năng

\---

ESP32-WROOM-32                 Vi điều khiển trung tâm, xử lý và truyền dữ liệu
SDS011                         Đo nồng độ bụi PM2.5 và PM10
DHT11                          Đo nhiệt độ và độ ẩm không khí
Module thẻ nhớ SD              Lưu trữ dữ liệu tại thiết bị
Pin Lithium-ion 18650          Cung cấp năng lượng cho hệ thống
Mạch sạc năng lượng mặt trời   Hỗ trợ nạp pin từ tấm pin mặt trời

## 4\. Công nghệ và công cụ

* **Nền tảng phát triển:** Arduino IDE
* **Thiết kế mạch:** KiCad
* **Giao tiếp phần cứng:** UART, SPI
* **Kết nối không dây:** Wi-Fi
* **Lưu trữ và hiển thị dữ liệu:** Google Sheets, Google Apps Script

## 5\. Thiết kế và triển khai

### 5.1. Thiết kế phần cứng

* Nghiên cứu, lựa chọn linh kiện và xây dựng sơ đồ nguyên lý.
* Thiết kế PCB bằng KiCad.
* Tích hợp ESP32 với cảm biến bụi SDS011, DHT11 và module thẻ nhớ SD.
* Thiết kế, lắp ráp và thử nghiệm mạch nguồn, hệ thống sạc pin và cấp
nguồn cho thiết bị.

### 5.2. Phát triển phần mềm nhúng

* Lập trình ESP32 để đọc dữ liệu từ các cảm biến.
* Xử lý dữ liệu đo và tính toán AQI cho PM2.5, PM10.
* Thiết lập kết nối Wi-Fi và truyền dữ liệu lên Google Sheets.
* Xây dựng cơ chế lưu dữ liệu trên thẻ SD để dự phòng khi kết nối mạng
không khả dụng.

### 5.3. Giám sát dữ liệu

* Sử dụng Google Sheets làm nền tảng lưu trữ dữ liệu trực tuyến.
* Phát triển giao diện bằng Google Apps Script để hiển thị và theo dõi
các thông số môi trường theo thời gian.

## 6\. Kết quả và năng lực thể hiện

Thông qua dự án, các nội dung kỹ thuật được triển khai gồm:

* Thiết kế sơ đồ nguyên lý và PCB bằng KiCad.
* Lắp ráp, tích hợp và kiểm tra phần cứng điện tử.
* Giao tiếp với cảm biến và module ngoại vi qua UART, SPI.
* Thiết kế hệ thống nguồn sử dụng pin và năng lượng mặt trời.
* Thu thập, xử lý, lưu trữ và truyền dữ liệu môi trường.
* Xây dựng giao diện giám sát dữ liệu trực tuyến.

## 7\. Định hướng ứng dụng

Hệ thống hướng đến việc giám sát chất lượng không khí tại khu vực triển
khai, cung cấp dữ liệu phục vụ theo dõi các thông số môi trường. Thiết
kế sử dụng các linh kiện phổ biến và nền tảng phần mềm trực tuyến nhằm
tối ưu chi phí triển khai.
