# 麵包辨識模型訓練

使用 Windows、Python 3.11.9、PyTorch 2.7.1 CPU 版與 YOLOv7-tiny。資料集有 24 張訓練影像與 6 張驗證影像，類別順序見 [data.yaml](../bread/data.yaml)。影像及標註可由 [Roboflow 資料集來源](../bread/README.dataset.txt) 取得，依 YAML 的路徑放置。

## 準備環境

在本專案根目錄開啟 PowerShell。已有 YOLOv7 工作目錄時，可使用另一個空白位置還原上游原始碼。

```powershell
git clone https://github.com/WongKinYiu/yolov7.git yolov7-pytorch
git -C yolov7-pytorch checkout a207844b1ce82d204ab36d87d496728d3d2348e7
Set-Location yolov7-pytorch
git apply ../yolo-training/pytorch-2.7.patch
Copy-Item ../yolo-training/01_yolo.py .
py -3.11 -m venv .venv_cpu
$python = '.\.venv_cpu\Scripts\python.exe'
& $python -m pip install torch==2.7.1 torchvision==0.22.1 --index-url https://download.pytorch.org/whl/cpu
& $python -m pip install -r requirements.txt numpy==1.23.5 opencv-python==4.11.0.86
& $python ../yolo-training/check_environment.py
Invoke-WebRequest https://github.com/WongKinYiu/yolov7/releases/download/v0.1/yolov7-tiny.pt -OutFile yolov7-tiny.pt
```

補丁讓 PyTorch 2.7 能載入舊版 YOLOv7 格式。請使用可信的模型權重與標註快取。

## 兩階段訓練

在 YOLOv7 工作目錄執行下列命令。YAML 使用 `X:/bread/...`，請先確認 `X:` 可用，再將它對應到本專案根目錄。

```powershell
subst X: (Resolve-Path ..).Path
$trainOptions = @('--data', 'X:/bread/data.yaml', '--cfg', 'cfg/training/yolov7-tiny.yaml',
                  '--hyp', 'data/hyp.scratch.p5.yaml', '--device', 'cpu', '--workers', '0',
                  '--batch-size', '4', '--img-size', '640', '640')
& $python -X utf8 train.py @trainOptions --epochs 150 --weights yolov7-tiny.pt --name bread_yolov7_tiny_cpu_final
& $python -X utf8 train.py @trainOptions --epochs 100 --weights runs/train/bread_yolov7_tiny_cpu_final/weights/last.pt --name bread_yolov7_tiny_cpu_continue100
```

第二階段從第一階段的 `last.pt` 微調並重新建立 optimizer。兩階段各自最高的驗證 mAP@0.5 分別為 0.9778、0.9951，mAP@0.5:0.95 分別為 0.5415、0.6119。資料量小，同一原圖的增強版本可能跨越訓練與驗證組，應以獨立影像驗證實際效果。

## 用 webcam 測試

```powershell
& $python 01_yolo.py --weights runs/train/bread_yolov7_tiny_cpu_continue100/weights/best.pt --device cpu
```

Enter 將當前畫面儲存至 `captures`，Esc 結束。此流程產生 PyTorch `.pt` 權重。板端 [20_bread](../20_bread/) 使用另外轉換的 Realtek `.nb`。
