import io
import os
import subprocess
import tempfile
from pathlib import Path

from flask import Flask, redirect, render_template_string, request, send_file, url_for
from werkzeug.utils import secure_filename

app = Flask(__name__)
app.config["MAX_CONTENT_LENGTH"] = int(os.getenv("MAX_UPLOAD_MB", "2")) * 1024 * 1024

OBFUSCATOR = os.getenv("OBFUSCATOR_PATH", "/app/obfuscator")
PROCESS_TIMEOUT = int(os.getenv("PROCESS_TIMEOUT_SECONDS", "30"))

HTML = """
<!doctype html>
<html lang="vi">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Lua Obfuscator Demo</title>
  <style>
    :root { color-scheme: dark; }
    body { margin: 0; min-height: 100vh; display: grid; place-items: center;
           font-family: system-ui, sans-serif; background: #111827; color: #e5e7eb; }
    .card { width: min(92vw, 560px); padding: 2rem; border-radius: 16px;
            background: #1f2937; box-shadow: 0 18px 50px #0008; }
    h1 { margin-top: 0; color: #86efac; }
    p { color: #cbd5e1; line-height: 1.5; }
    input[type=file] { width: 100%; margin: 1rem 0; padding: .8rem; box-sizing: border-box;
                       background: #111827; border: 1px solid #4b5563; border-radius: 8px; }
    button { width: 100%; padding: .85rem; border: 0; border-radius: 8px;
             background: #16a34a; color: white; font-size: 1rem; font-weight: 700; cursor: pointer; }
    button:hover { background: #15803d; }
    .error { margin-top: 1rem; padding: .8rem; border-radius: 8px; background: #7f1d1d; }
    .note { font-size: .88rem; color: #9ca3af; }
  </style>
</head>
<body>
  <main class="card">
    <h1>Lua Obfuscator Demo</h1>
    <p>Upload một file <code>.lua</code>. Ứng dụng sẽ biên dịch và tạo file Lua loader để tải xuống.</p>
    <form method="post" action="/obfuscate" enctype="multipart/form-data">
      <input type="file" name="lua_file" accept=".lua,text/x-lua" required>
      <button type="submit">Mã hóa và tải xuống</button>
    </form>
    <p class="note">Giới hạn mặc định: 2 MB/file, thời gian xử lý tối đa 30 giây.</p>
    {% if error %}<div class="error">{{ error }}</div>{% endif %}
  </main>
</body>
</html>
"""


def error_page(message, status=400):
    return render_template_string(HTML, error=message), status


@app.get("/")
def index():
    return render_template_string(HTML, error=None)


@app.get("/healthz")
def healthz():
    return {"status": "ok"}


@app.get("/manus-routes.json")
def manus_routes():
    return {"routes": [{"path": "/", "title": "Lua Obfuscator Demo"}]}


@app.errorhandler(413)
def too_large(_error):
    return error_page("File vượt quá giới hạn dung lượng cho phép.", 413)


@app.get("/obfuscate")
def obfuscate_get():
    return redirect(url_for("index"))


@app.post("/obfuscate")
def obfuscate():
    uploaded = request.files.get("lua_file")
    if uploaded is None or not uploaded.filename:
        return error_page("Vui lòng chọn một file Lua.")

    original_name = secure_filename(uploaded.filename)
    if not original_name.lower().endswith(".lua"):
        return error_page("Chỉ chấp nhận file có phần mở rộng .lua.")

    if not Path(OBFUSCATOR).is_file():
        app.logger.error("Obfuscator binary not found: %s", OBFUSCATOR)
        return error_page(
            "Môi trường preview chưa có binary obfuscator. Hãy chạy website bằng Docker "
            "để biên dịch và sử dụng pipeline C++/Lua.",
            503,
        )

    with tempfile.TemporaryDirectory(prefix="lua-obfuscator-") as workdir:
        input_path = Path(workdir) / "input.lua"
        output_path = Path(workdir) / "output.lua"
        uploaded.save(input_path)

        try:
            completed = subprocess.run(
                [OBFUSCATOR, str(input_path), str(output_path)],
                check=False,
                capture_output=True,
                text=True,
                timeout=PROCESS_TIMEOUT,
            )
        except subprocess.TimeoutExpired:
            return error_page("Quá trình xử lý vượt quá thời gian cho phép.", 504)
        except OSError:
            app.logger.exception("Cannot start obfuscator")
            return error_page("Không thể khởi chạy obfuscator trên máy chủ.", 500)

        if completed.returncode != 0 or not output_path.is_file():
            detail = (completed.stderr or completed.stdout or "Lỗi không xác định").strip()
            app.logger.error("obfuscator failed: %s", detail)
            return error_page("Obfuscator không xử lý được file Lua. Kiểm tra cú pháp đầu vào.", 422)

        download_name = f"{Path(original_name).stem}_obfuscated.lua"
        output_bytes = io.BytesIO(output_path.read_bytes())
        return send_file(
            output_bytes,
            as_attachment=True,
            download_name=download_name,
            mimetype="text/plain; charset=utf-8",
        )


if __name__ == "__main__":
    port = int(os.getenv("PORT", "3000"))
    app.run(host="0.0.0.0", port=port)
