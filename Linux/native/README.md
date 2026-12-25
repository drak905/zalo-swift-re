# Olaz • Linux ngoại tuyến

Chạy trên máy tính Linux x86-64 có GTK 3 (bản đóng gói được build trên Ubuntu 22.04).
Không cần trình duyệt, tài khoản, máy chủ hay quyền quản trị để chạy nếu đã có GTK 3.

```sh
tar -xzf olaz-linux-x86_64.tar.gz
./Olaz/olaz
```

Nếu thiếu libgtk-3.so.0, cài libgtk-3-0 trên Ubuntu 22.04 hoặc libgtk-3-0t64 trên Ubuntu 24.04.

1. Mở Minh Anh, bấm **Xem lại** dưới tin mẫu đã thu hồi, rồi **Ẩn đi**.
2. Nhập tin và nhấn Enter hoặc **Gửi**. Bấm **Bạn** để đổi vai người gửi.
3. Bấm **Thu hồi** ở tin bất kỳ. Tin đã thu hồi không hiện nội dung trong
   tìm kiếm hay bản xem trước, kể cả khi đang xem lại. Đổi hội thoại sẽ ẩn lại.

Đây là bản thử giao diện riêng bằng C++/GTK 3, không kết nối Zalo, không khôi phục
tin thật. Chỉ dùng dữ liệu mẫu và nội dung bạn nhập trong RAM. Thoát để đặt lại.

## Build from source

From this directory (repository: Linux/native), with g++, make, pkg-config and
libgtk-3-dev installed:

```sh
make test
make -B olaz
./olaz
```

Run `make package` from the checkout to bundle the binary, source and license.
