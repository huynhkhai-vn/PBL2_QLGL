PBL2 - QUAN LY BAN DO VA TIM DUONG
=================================

PROJECT CO 2 CACH CHAY:

1. GIAO DIEN DO HOA (KHUYEN NGHI)
   - Cai Qt 6 Widgets cho MSYS2 UCRT64 neu chua co:
     pacman -S mingw-w64-ucrt-x86_64-qt6-base
   - Mo thu muc goc PBL2 - Copy bang VS Code.
   - Chay trong terminal:
     .\build_gui.bat
   - Giao dien co ban cho phep chon diem di/den, tim duong ngan nhat,
     tim duong nhanh nhat va mo phong taxi di theo tuyen.
   - Nut "Quan ly du lieu" cho phep them, sua va xoa giao lo/duong; thay doi
     duoc luu vao hai file trong Data/.

2. PHIEN BAN CONSOLE
   - Chay:
     .\build_gui.bat

CAU TRUC CHINH
- Data/: du lieu giao lo va duong.
- include/BLL/: nghiep vu tim tuyen va giao dien repository.
- include/DAL/: doc du lieu ban do tu file text.
- include/DataStructures/: cac lop OOP va cau truc du lieu ban do.
- include/dijkstra.h: thuat toan Dijkstra.
- include/taxi.h: lop mo phong taxi goc.
- include/DataStructures/map/: cac lop ban do, giao lo lien ket va adjacency.
- include/DataStructures/priorityqueue/: hang doi uu tien.
- GUI/gui_main.cpp: diem vao cua giao dien Qt.
- GUI/map_widget.h: widget ve ban do va xu ly zoom/pan.
- GUI/management_dialog.h: giao dien quan ly giao lo/duong.
- GUI/main_window.h: cua so chinh va luong dieu phoi.
- GUI/gui_utils.h: mau va ham tien ich chung cua giao dien.
- main.cpp: chuong trinh console goc.

LUU Y
- Chay lenh tu thu muc goc PBL2 - Copy de chuong trinh doc duoc Data/.
- build_gui.bat can GCC/MSYS2 UCRT64 va Qt 6 Widgets da duoc cai dat.
- Ma nguon va thuat toan Dijkstra goc duoc giu lai; map duoc bo sung hai ham
  truy cap giao lo/duong theo chi so de ve ban do.
- GUI goi RouteManager (BLL); RouteManager goi MapDataAccess
  (DAL) doc intersections.txt va roads.txt. De thay doi nguon du lieu, hay thay
  implementation tai diem khoi tao trong GUI/gui_main.cpp.
