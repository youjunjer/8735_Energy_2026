"""Check the local Python, PyTorch and YOLOv7 runtime."""

import sys


def main() -> None:
    print(f"Python: {sys.version.split()[0]}")

    try:
        import torch
    except ImportError as exc:
        raise SystemExit(f"PyTorch import failed: {exc}") from exc

    print(f"PyTorch: {torch.__version__}")
    print(f"CUDA available: {torch.cuda.is_available()}")
    if torch.cuda.is_available():
        print(f"CUDA runtime: {torch.version.cuda}")
        print(f"GPU: {torch.cuda.get_device_name(0)}")
        x = torch.rand((2, 3), device="cuda")
        print(f"CUDA tensor test: {x.device}, mean={x.mean().item():.6f}")

    import cv2
    import numpy

    print(f"OpenCV: {cv2.__version__}")
    print(f"NumPy: {numpy.__version__}")
    print("YOLOv7 environment: OK")


if __name__ == "__main__":
    main()
