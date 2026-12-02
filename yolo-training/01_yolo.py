"""YOLOv7 webcam detector.

ENTER: save the current annotated frame.
ESC:   exit.
"""

import argparse
import time
from datetime import datetime
from pathlib import Path

import cv2
import torch
from numpy import random

from models.experimental import attempt_load
from utils.datasets import letterbox
from utils.general import check_img_size, non_max_suppression, scale_coords
from utils.plots import plot_one_box
from utils.torch_utils import select_device


def save_frame(frame, output_dir: Path) -> Path:
    output_dir.mkdir(parents=True, exist_ok=True)
    output_path = output_dir / f"capture_{datetime.now():%Y%m%d_%H%M%S}.jpg"

    # imencode avoids OpenCV's Windows Unicode-path limitation.
    ok, encoded = cv2.imencode(".jpg", frame)
    if not ok:
        raise RuntimeError("無法將影像編碼為 JPG")
    output_path.write_bytes(encoded.tobytes())
    return output_path


def run(weights: Path, camera: int, image_size: int, conf: float, iou: float, device_name: str) -> None:
    device = select_device(device_name)
    model = attempt_load(str(weights), map_location=device)
    stride = int(model.stride.max())
    image_size = check_img_size(image_size, s=stride)
    names = model.module.names if hasattr(model, "module") else model.names
    colors = [[random.randint(0, 255) for _ in range(3)] for _ in names]
    half = device.type != "cpu"
    if half:
        model.half()

    capture = cv2.VideoCapture(camera, cv2.CAP_DSHOW)
    if not capture.isOpened():
        capture = cv2.VideoCapture(camera)
    if not capture.isOpened():
        raise RuntimeError(f"無法開啟 webcam（camera={camera}）")

    window_name = "YOLOv7 Webcam | ENTER: capture | ESC: exit"
    cv2.namedWindow(window_name, cv2.WINDOW_NORMAL)
    output_dir = Path(__file__).resolve().parent / "captures"
    print(f"Device: {device}")
    print("按 ENTER 拍照存檔；按 ESC 結束。")

    try:
        while True:
            ok, frame = capture.read()
            if not ok:
                print("讀取 webcam 畫面失敗。")
                break

            image = letterbox(frame, image_size, stride=stride, auto=False)[0]
            image = image[:, :, ::-1].transpose(2, 0, 1)
            image = torch.from_numpy(image.copy()).to(device)
            image = image.half() if half else image.float()
            image /= 255.0
            image = image.unsqueeze(0)

            with torch.no_grad():
                prediction = model(image)[0]
            detections = non_max_suppression(prediction, conf, iou)[0]

            if detections is not None and len(detections):
                detections[:, :4] = scale_coords(image.shape[2:], detections[:, :4], frame.shape).round()
                for *xyxy, confidence, class_id in reversed(detections):
                    label = f"{names[int(class_id)]} {confidence:.2f}"
                    plot_one_box(xyxy, frame, label=label, color=colors[int(class_id)], line_thickness=2)

            cv2.putText(frame, "ENTER: capture | ESC: exit", (12, 30), cv2.FONT_HERSHEY_SIMPLEX,
                        0.75, (0, 255, 255), 2, cv2.LINE_AA)
            cv2.imshow(window_name, frame)
            key = cv2.waitKey(1) & 0xFF

            if key in (10, 13):
                path = save_frame(frame, output_dir)
                print(f"已儲存：{path}")
            elif key == 27:
                break
    finally:
        capture.release()
        cv2.destroyAllWindows()


def main() -> None:
    project_dir = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description="YOLOv7 webcam object detection")
    parser.add_argument("--weights", type=Path, default=project_dir / "yolov7.pt")
    parser.add_argument("--camera", type=int, default=0)
    parser.add_argument("--img-size", type=int, default=640)
    parser.add_argument("--conf", type=float, default=0.25)
    parser.add_argument("--iou", type=float, default=0.45)
    parser.add_argument("--device", default="", help="留白自動選擇 CUDA；無 CUDA 時使用 CPU")
    args = parser.parse_args()

    if not args.weights.exists():
        raise FileNotFoundError(f"找不到 YOLOv7 權重：{args.weights}")
    run(args.weights, args.camera, args.img_size, args.conf, args.iou, args.device)


if __name__ == "__main__":
    main()
