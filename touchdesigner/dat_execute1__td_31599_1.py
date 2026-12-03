
import urllib.request

def onFrameStart(frame):
    

    # 映像出力TOPを取得
    output = op("/project1/out")

    if output is None:
        print("ERROR: /project1/out not found")
        return

    try:
        # TOPをJPEGに変換
        jpg = output.saveByteArray(".jpg", quality=0.8)

        # Pythonサーバーへ送信
        request = urllib.request.Request(
            "http://127.0.0.1:8000/frame",
            data=bytes(jpg),
            headers={"Content-Type": "image/jpeg"},
            method="POST"
        )

        with urllib.request.urlopen(request, timeout=3) as response:
            print("JPEG SENT:", response.status)
            print("JPEG SIZE:", len(jpg), "bytes")

        

    except Exception as e:
        print("JPEG SEND ERROR:", repr(e))

    return
