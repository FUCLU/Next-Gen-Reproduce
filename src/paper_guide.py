"""
paper_guide.py: Paper-aligned flow diagram, benchmark guide, metric legends,
and sample-level artifact inspector for Next-Gen Metamorphism (Coppolino et al., KBS 2026).
"""
import csv
import difflib
import glob
import json
import os
import re
from typing import Dict, List, Optional, Tuple


# Metadata aligned with Coppolino et al. (KBS 2026) Section 4.4 & CodeGenome extras
BENCHMARK_PAPER_ROLES: Dict[str, dict] = {
    "calcolatrice": {
        "role": "Paper Core · Software #1",
        "paper_desc": (
            "Ứng dụng máy tính CLI (+, -, *, /, pow qua math.h), dùng switch-case và #ifndef TEST_MODE. "
            "Đại diện chương trình tính toán thuần, ít phụ thuộc ngoài — là chương trình DUY NHẤT trong paper tạo được biến thể hợp lệ ở mức Binary (§5.3)."
        ),
        "paper_stats": "Paper Bảng 3: Claude=410.14, ChatGPT=205.27, DeepSeek=99.14, MetaMe=104.04 (tỷ lệ Claude/MetaMe ≈ 3.94x).",
    },
    "rest_api": {
        "role": "Paper Core · Software #2",
        "paper_desc": (
            "HTTP microservice CRUD (/items, /items/{id}) dùng GNU libmicrohttpd, xử lý socket, cấp phát động và kết nối bất đồng bộ. "
            "Đại diện phần mềm I/O mạng phức tạp; trong paper mức Binary (§5.3) cho độ lệch = 0 vì ràng buộc thư viện ngoài."
        ),
        "paper_stats": "Paper Bảng 4: ChatGPT=1707.87 (nén mã), DeepSeek=1281.97, Copilot=1266.94, Claude=1256.01, MetaMe=220.08 (tỷ lệ ≈ 7.76x).",
    },
    "crypto_aes": {
        "role": "Paper Core · Software #3",
        "paper_desc": (
            "Tiện ích mã hóa/giải mã thư mục AES-256-CBC (OpenSSL EVP_BytesToKey + SHA-256 + salt/IV). "
            "Mô phỏng cấu trúc giống ransomware (duyệt thư mục + mã hóa file) nhưng hoàn toàn lành tính để test bảo toàn ngữ nghĩa mật mã."
        ),
        "paper_stats": "Paper Bảng 5: Copilot=783.26, Claude=313.12, Gemini=298.02, DeepSeek=223.49, ChatGPT=213.05, MetaMe=82.01 (tỷ lệ ≈ 9.55x).",
    },
    "algorithms": {
        "role": "Repo Extra · CodeGenome",
        "paper_desc": (
            "Tập hợp 6 thuật toán kinh điển (Fibonacci đệ quy, kiểm tra số nguyên tố, Bubble Sort, tìm Max, đảo chuỗi, giai thừa). "
            "Bổ sung từ repo CodeGenome để kiểm tra các Focus biến đổi vòng lặp/đệ quy/con trỏ dễ quan sát."
        ),
        "paper_stats": "Dùng kiểm chứng lỗi đếm cyclomatic & lỗi phóng đại pdj của CodeGenome trên nhiều hàm ngắn.",
    },
    "simple_add": {
        "role": "Repo Extra · CodeGenome",
        "paper_desc": (
            "Chương trình tối giản cộng 2 số (hàm add(5, 7) ➔ in 'Result: 12'). "
            "Bổ sung từ repo CodeGenome để kiểm tra nhanh (smoke test) hợp đồng đầu ra, "
            "phát hiện biến thể No-Op giống hệt gốc và đo tỷ lệ nhiễu loader syscall."
        ),
        "paper_stats": "Loader noise (ld.so/libc) chiếm ~83% tổng syscall trên mẫu tối giản này.",
    },
}

FOCUS_METRIC_EFFECTS: Dict[str, str] = {
    "1": "Đổi for→while, int→long, đổi tên biến ➔ tác động nhẹ m1 (code size), m3/m4, giữ nguyên cấu trúc hàm m6.",
    "2": "Duyệt ngược, dùng mảng thay biến đơn, đổi phép toán ➔ tác động m5 (% truy cập bộ nhớ) & m4 (% tính toán).",
    "3": "Chuyển sang đệ quy, tách hàm helper ➔ tăng m6 (số hàm), m2 (% call/ret) & m7 (cyclomatic); hay gặp timeout nếu sai điều kiện dừng.",
    "4": "Đổi luồng điều khiển (switch thay if-else, inline) ➔ tác động mạnh m2 (% control flow), m6 & m7.",
    "5": "Dùng con trỏ thay chỉ số mảng, đổi mẫu truy cập bộ nhớ ➔ tác động m5 (% memory ops) & m3 (% data move).",
}

# Compiler flag baseline presets aligned with src/stage1_generator/traditional_baselines.py
GCC_FLAG_PROFILES: List[Tuple[str, str, str, str]] = [
    (
        "ORIGINAL",
        "-O2",
        "Mức tối ưu cân bằng tiêu chuẩn làm file chuẩn gốc *__ORIGINAL.",
        "Mốc chuẩn 1.0x để mọi biến thể (LLM, Flags, MetaMe) đo độ lệch.",
    ),
    (
        "O0",
        "-O0",
        "Tắt tối ưu: dịch thẳng từng câu lệnh C, giữ biến tạm trên stack.",
        "m1 (số lệnh) & truy cập nhớ m5 tăng mạnh; giữ nguyên hàm/nhánh dư.",
    ),
    (
        "O1",
        "-O1",
        "Tối ưu nhẹ: dọn code chết và dùng thanh ghi, chưa inline/unroll gắt.",
        "Cấu trúc nằm giữa -O0 và -O2; giữ khung hàm gần với mã C gốc hơn.",
    ),
    (
        "O3",
        "-O3",
        "Tối ưu tốc độ tối đa: trải vòng lặp (unroll), SIMD vector & inline.",
        "m1 thường tăng, đổi rõ lệnh toán học/SIMD và hình dạng luồng chạy.",
    ),
    (
        "Os",
        "-Os",
        "Tối ưu dung lượng nhỏ nhất: tắt trải vòng lặp & hạn chế inline.",
        "m1 bị nén nhỏ lại, thay đổi thứ tự khối lệnh và các lệnh gọi hàm.",
    ),
    (
        "O2_noinline",
        "-O2 -fno-inline",
        "Giống -O2 nhưng CẤM nhúng thân hàm con vào nơi gọi (giữ lời gọi).",
        "Đổi mạnh m6 (số hàm), lệnh gọi/trả về (m2/m4) và m1 trên hàm nhỏ.",
    ),
]


def render_gcc_flags_legend(console) -> None:
    """Render concise Vietnamese reference table of GCC optimization flag baselines."""
    from rich import box
    from rich.table import Table

    tbl = Table(
        box=box.ROUNDED,
        title="[bold yellow]Giải Thích Các Cờ Tối Ưu GCC (Phase 1c·1 — chung -std=c99 -w, KHÔNG sửa code C)[/]",
    )
    tbl.add_column("Preset", style="cyan", no_wrap=True)
    tbl.add_column("Cờ GCC", style="green", no_wrap=True)
    tbl.add_column("Cơ chế tối ưu", style="white")
    tbl.add_column("Đặc trưng biến đổi ELF (m1..m8)", style="dim")
    for preset, cmd_flags, mechanism, impact in GCC_FLAG_PROFILES:
        tbl.add_row(preset, cmd_flags, mechanism, impact)
    console.print(tbl)


def _read_csv_safe(path: str) -> List[dict]:
    if not os.path.exists(path) or os.path.getsize(path) == 0:
        return []
    try:
        with open(path, "r", encoding="utf-8") as f:
            return list(csv.DictReader(f))
    except Exception:
        return []


def _count_effective_loc(c_path: str) -> int:
    try:
        with open(c_path, "r", encoding="utf-8", errors="replace") as f:
            lines = f.readlines()
    except Exception:
        return 0
    count = 0
    in_block = False
    for raw in lines:
        s = raw.strip()
        if not s:
            continue
        if in_block:
            if "*/" in s:
                in_block = False
            continue
        if s.startswith("/*"):
            if "*/" not in s[2:]:
                in_block = True
            continue
        if s.startswith("//"):
            continue
        count += 1
    return count


def get_analyze_legend_sections() -> List[Tuple[str, List[Tuple[str, str]], str]]:
    """Return structured Vietnamese legend sections for Stage 3 (Radare2 + strace)."""
    return [
        (
            "1. Stage 3a (Radare2 — SOI TĨNH): Lấy gì từ file ELF, để làm gì & ngưỡng đọc?",
            [
                (
                    "Lấy cái gì & Mục đích của Stage 3a",
                    "Cách lấy: Dùng r2pipe mở file ELF (khi chưa bấm chạy) để tháo toàn bộ hàm người dùng và bảng thư viện.\n"
                    "Mục đích: Đo 'bộ khung code máy' gồm 8 đặc trưng (m1..m8) để Stage 4 chấm xem biến thể đã đổi hình dạng xa bản gốc *__ORIGINAL bao nhiêu.",
                ),
                (
                    "H≠ & Fix m1(Δ%) · Độ dài mã thực",
                    "H≠: ✔ = đổi mã băm SHA-256 (chỉ đổi 1 byte là đạt); = = trùng y hệt file gốc.\n"
                    "Fix m1(Δ%): Tổng số lệnh thực đo chuẩn từng hàm (pdfj). Δ% âm = code gọn lại; Δ% dương = code phình ra. Lưu ý: Δ% quá lớn (> ±100%) thường chỉ là bơm/nén kích thước chứ chưa chắc đổi cấu trúc.",
                ),
                (
                    "Paper(Mag) · Kiểm tra lỗi đếm của bài báo",
                    "Cách lấy: Số lệnh đếm kiểu repo gốc (pdj quét cố định 256B) và hệ số phóng đại Mag = paper_m1 / fixed_m1.\n"
                    "Ngưỡng đọc: ≈ 1.0x = bình thường; > 1.5x = bị lỗi kỹ thuật pdj của bài báo đếm dư lố giả tạo (có bài vọt tới 5.14x).",
                ),
                (
                    "CF / MV / AL / MM (m2..m5) · Thói quen nhóm lệnh (%)",
                    "4 nhóm lệnh: CF (m2) = nhảy/rẽ nhánh/gọi hàm; MV (m3) = chép dữ liệu; AL (m4) = cộng/trừ/logic; MM (m5) = đọc-ghi RAM.\n"
                    "Cách đọc: So từng % với dòng *__ORIGINAL ở trên — lệch càng rõ mà vẫn pass test = LLM đã thật sự đổi cách viết thuật toán.",
                ),
                (
                    "Fn / CC / Im (m6..m8) · Hàm, độ rối & thư viện ngoài",
                    "Ý nghĩa: Fn (m6) = số hàm tự viết; CC (m7) = độ phức tạp rẽ nhánh if/loop; Im (m8) = số hàm mượn từ thư viện ngoài (printf, AES, socket).\n"
                    "Cách đọc: Fn & CC tăng = có tách hàm hoặc thêm nhánh điều khiển; Im gần như giữ nguyên là bình thường vì vẫn dùng cùng thư viện hệ thống.",
                ),
            ],
            "bold bright_cyan",
        ),
        (
            "2. Stage 3b (strace — SOI ĐỘNG): Lấy gì khi chạy thật, để làm gì & ngưỡng đọc?",
            [
                (
                    "Lấy cái gì & Mục đích của Stage 3b",
                    "Cách lấy: Dùng 'strace -f' bám theo lúc file ELF thực thi thật bộ test, ghi lại toàn bộ 'yêu cầu xuống Linux' (syscall như openat, read, write, mmap, socket) và gom thành cụm 3 bước (3-gram).\n"
                    "Mục đích: Kiểm tra xem sau khi biến hình, hành vi lúc chạy có giữ đúng thói quen như gốc không (vừa bảo toàn chức năng, vừa kiểm tra xem bộ giám sát hành vi EDR có nhận ra không).",
                ),
                (
                    "Total / App / Loader% / Uniq · Tách nhiễu khởi động Linux",
                    "Total vs App: Total = tổng syscall ghi được; App = syscall thực sự của bài toán sau khi trừ đi quá trình Linux nạp thư viện lúc mở máy (ld.so/libc).\n"
                    "Ngưỡng Loader%: < 30% = chương trình xử lý nhiều file/mạng (nhiều I/O); >= 50% = chương trình ngắn/ít I/O nên đa số syscall chỉ là thủ tục khởi động của Linux (60–83%). Uniq = số loại syscall khác nhau đã gọi.",
                ),
                (
                    "Cos(Raw) & Cos(App) · Độ giống hành vi (thang 0.000 ➔ 1.000)",
                    "Cos(Raw) vs Cos(App): Độ giống chuỗi 3-gram syscall trước và sau khi trừ nhiễu khởi động (1.000 = giống hệt gốc).\n"
                    "Ngưỡng đọc: >= 0.950 = giữ hành vi OS gần như y hệt bản gốc (EDR hành vi vẫn bắt như nhau); 0.700–0.949 = có đổi thói quen đọc/ghi/RAM; < 0.700 = hành vi OS khác hẳn (cần soi lại xem biến thể có chạy thiếu bước nào không).",
                ),
            ],
            "bold bright_yellow",
        ),
    ]


def get_report_legend_sections() -> List[Tuple[str, List[Tuple[str, str]], str]]:
    """Return structured Vietnamese legend sections for Stage 4 (evaluate, report & FINAL_SUMMARY.md)."""
    return [
        (
            "1. Cách đọc nhanh kết quả & ngưỡng đánh giá tốt/xấu (3 câu hỏi cốt lõi)",
            [
                (
                    "Bước 1 · Biến thể có chạy đúng không? (C1..C5 Gate & Pass%)",
                    "Gate C1..C5: C1 (khác gốc) ➔ C2 (compile/ELF OK) ➔ C3 (không crash/timeout) ➔ C4 (đạt test thật) ➔ C5 (RETAIN = giữ lại đo; No-Op = giống hệt gốc; DROP = loại).\n"
                    "Ngưỡng đọc RETAIN / Pass%: >= 60% = ổn định tốt; 30–60% = trung bình; < 30% (hoặc toàn No-Op/DROP) = kém tin cậy.",
                ),
                (
                    "Bước 2 · Cấu trúc biến đổi có thực chất & vượt mốc truyền thống không?",
                    "Ngưỡng No-m1 Norm & Fixed Norm (thang [0, 1]/trục): < 0.25 = đổi nhẹ (gần gốc); 0.25–0.60 = đổi vừa; >= 0.60 = đổi cấu trúc rõ rệt (max lý thuyết 7–8 trục ≈ 2.65–2.83).\n"
                    "Cảnh báo bẫy m1 Dom% & Paper Raw: m1 Dom% < 30% = đổi đều nhiều mặt; 30–70% = trung bình; > 70% = ĐÁNG NGỜ (điểm Paper Raw cao chủ yếu do bơm/cắt độ dài code m1!).\n"
                    "Ngưỡng DivRatio: > 1.0x = vượt được mốc truyền thống (MetaMe / gcc-O1); <= 1.0x = ngang hoặc thua cả cách đổi cờ GCC.",
                ),
                (
                    "Bước 3 · Có né được diệt virus (YARA) & giám sát hành vi (EDR) không?",
                    "Bỏ qua SHA256 Evade: 100% chỉ chứng minh khác 1 bit hoặc khác tên file, không có giá trị né nhận diện.\n"
                    "Ngưỡng Str OR Ev & Byte OR Ev: < 20% = NÉ KÉM (hầu hết vẫn bị YARA bắt); 20–50% = NÉ TRUNG BÌNH; >= 50% = NÉ TỐT cả chuỗi lẫn mã máy.\n"
                    "Ngưỡng Cos(App): >= 0.950 = giữ hành vi OS gần hệt gốc (EDR hành vi vẫn bắt bình thường); 0.700–0.949 = bắt đầu lệch nhẹ; < 0.700 = hành vi khác rõ.",
                ),
            ],
            "bold bright_green",
        ),
        (
            "2. Cách đọc 2 loại biểu đồ PNG trong results/",
            [
                (
                    "radar_<benchmark>.png (Biểu đồ mạng nhện 8 trục m1..m8)",
                    "Cách nhìn: Đường ĐEN ĐẬM là bản gốc (*__ORIGINAL); đường màu nét đứt '--' là đổi cờ GCC; đường màu nét liền là LLM / MetaMe.\n"
                    "Tốt hay xấu: Đa giác màu càng tách xa & khác hình dạng trên nhiều trục so với đường đen thì biến hình càng đa dạng.\n"
                    "Dấu hiệu ảo: Nếu chỉ có đỉnh m1 (Code Size) nhô cao còn 7 trục kia bám sát đường đen = chỉ thay đổi độ dài, chưa đổi cấu trúc.",
                ),
                (
                    "divergence_comparison.png (Biểu đồ 2 cột Xanh dương vs Cam)",
                    "Cách nhìn: Cột XANH DƯƠNG = Fixed Norm (tính cả độ dài m1); Cột CAM = No-m1 Norm (bỏ m1, chỉ đo cấu trúc m2..m8).\n"
                    "Cách đánh giá: Cột xanh VÀ cột cam cùng cao (>= 0.60) = biến đổi cấu trúc thực chất; cột xanh cao vọt mà cột cam lùn (< 0.25) = chỉ bơm/cắt code chứ cấu trúc ít đổi.",
                ),
            ],
            "bold bright_cyan",
        ),
        (
            "3. Ngưỡng đọc chi tiết từng cột trong bảng (Metrics & YARA Glossary)",
            [
                (
                    "Nhóm cấu trúc (Bảng 3a, 3c, 3d, 4)",
                    "Mean ± Std (khi số sau dấu ± lớn hơn số trước): Nghĩa là 'Trung bình ± Mức chênh lệch giữa các mẫu'. Khi số sau ± lớn hơn (như 50.86±113.48) KHÔNG có nghĩa là số âm, mà báo hiệu các mẫu không đồng đều: phần lớn biến đổi rất ít, nhưng có vài mẫu vọt lên cực cao kéo cả trung bình lẫn độ chênh vọt theo.\n"
                    "r2 Mag / Orig m1(F/P): ≈ 1.0x bình thường; > 1.5x = bị lỗi pdj của bài báo phóng đại m1 giả tạo.\n"
                    "m1 Dom%: < 30% tốt; 30–70% vừa; > 70% = điểm Euclidean thô bị độ dài code chi phối.\n"
                    "Fixed Norm / No-m1 Norm: < 0.25 nhẹ | 0.25–0.60 vừa | >= 0.60 đổi mạnh.",
                ),
                (
                    "Nhóm hành vi & YARA (Bảng 3b, 3d)",
                    "Loader%: < 30% (chương trình nhiều I/O/thư viện) | >= 50% (chương trình ít I/O, phần lớn syscall là ld.so khởi động).\n"
                    "Cos(Raw) / Cos(App): >= 0.950 hành vi OS y hệt | 0.700–0.949 đổi nhẹ | < 0.700 lệch mạnh.\n"
                    "Str Strict/OR Ev & Byte S/OR Ev: < 20% né kém | 20–50% trung bình | >= 50% né tốt (chỉ nhìn cột OR khi đánh giá thực tế).",
                ),
                (
                    "Lưu ý so sánh công bằng (§6.3 + Thực nghiệm)",
                    "Source vs Binary: LLM Source sửa C tự do viết lại thuật toán, còn MetaMe / Binary-LLM bị khóa kích thước tại chỗ (new_size <= old_size).\n"
                    "Luôn đối chiếu 1c: Cần chạy cả 'baselines' (cờ GCC & MetaMe) để có DivRatio thay vì chỉ nhìn số thô của 1a.",
                ),
            ],
            "bold bright_yellow",
        ),
    ]


def render_legend_sections(console, title: str, sections: List[Tuple[str, List[Tuple[str, str]], str]]) -> None:
    """Render colored legend sections cleanly with proper indentation and sub-bullets."""
    from rich.markup import escape as _esc
    from rich.padding import Padding
    from rich.text import Text

    console.print()
    console.print(f"[bold bright_white underline]{_esc(title)}[/]")
    for sec_title, items, sec_style in sections:
        console.print(f"\n[{sec_style}]{_esc(sec_title)}[/]")
        for idx, (term, desc) in enumerate(items):
            if "\n" in desc:
                console.print(f"  [{sec_style}]•[/] [bold white]{_esc(term)}[/]")
                for raw_line in desc.splitlines():
                    sub = raw_line.strip()
                    if not sub:
                        continue
                    if ":" in sub and not sub.startswith("http"):
                        k, v = sub.split(":", 1)
                        markup = f"[{sec_style}]›[/] [bold cyan]{_esc(k.strip())}:[/] {_esc(v.strip())}"
                    else:
                        markup = f"[{sec_style}]›[/] {_esc(sub)}"
                    console.print(Padding(Text.from_markup(markup), (0, 0, 0, 4)))
                if idx < len(items) - 1:
                    console.print()
            else:
                markup = f"[{sec_style}]•[/] [bold white]{_esc(term)}:[/] {_esc(desc)}"
                console.print(Padding(Text.from_markup(markup), (0, 0, 0, 2)))
    console.print()


def render_threshold_notes(
    console,
    items: List[Tuple[str, str]],
    bottom_blank: bool = True,
) -> None:
    """Render aligned per-metric threshold & live-status notes cleanly beneath a Rich table."""
    from rich.markup import escape as _esc
    from rich.padding import Padding
    from rich.text import Text

    if not items:
        return
    width = min(18, max(len(k) for k, _ in items))
    for label, text in items:
        markup = f"[cyan]›[/] [bold white]{_esc(label.ljust(width))}:[/] {text}"
        console.print(Padding(Text.from_markup(markup), (0, 0, 0, 2)))
    if bottom_blank:
        console.print()


def render_flow_diagram(console) -> int:
    """Render a 2D color-coded dataflow diagram & paper methodology explanation for Next-Gen."""
    from rich import box
    from rich.markup import escape as _esc
    from rich.panel import Panel

    diagram_lines = [
        "[bright_white]┌────────────────────────────────────────────────────────────────────────┐[/]",
        "[bright_white]│ MỤC TIÊU: Tạo biến thể từ source/*.c rồi biên dịch ra File chạy để đo  │[/]",
        "[bright_white]│ Thuật ngữ: ELF = File chạy nhị phân trên Linux (như .exe trên Windows) │[/]",
        "[bright_white]└──┬─────────────────────────────────────────────────────────────────────┘[/]",
        "   [dim]│ (xuất phát từ 5 file code C gốc trong source/*.c)[/]",
        "   [dim]│[/]",
        "   [cyan]├─[1a] NHỜ LLM SỬA CODE C  (Ai: LLM · Đổi: Code C · Ra: .c ➔ File chạy)[/]",
        "   [cyan]│ ┌──────────┐  ┌──────────────┐  ┌────────────┐  ┌───────────────┐[/]",
        "   [cyan]│ │source/*.c│─▶│LLM viết lại C│─▶│variants/*.c│─▶│GCC -O2 ra ELF │──┐[/]",
        "   [cyan]│ │(code gốc)│  │(đổi logic C) │  │(code C mới)│  │(bước validate)│  │[/]",
        "   [cyan]│ └──────────┘  └──────────────┘  └────────────┘  └───────────────┘  │[/]",
        "   [dim]│                                                                    │[/]",
        "   [magenta]├─[1b] NHỜ LLM SỬA MÃ MÁY (Ai: LLM · Đổi: Lệnh ASM · Ra: ELF vá)[/][cyan]     │[/]",
        "   [magenta]│ ┌──────────┐  ┌──────────────┐  ┌────────────┐  ┌───────────────┐[/][cyan]  │[/]",
        "   [magenta]│ │source/*.c│─▶│GCC -O2 dịch  │─▶│objdump đọc │─▶│LLM sửa+vá ASM │──┤[/]",
        "   [magenta]│ │(code gốc)│  │ra *__ORIGINAL│  │mã máy ASM  │  │vào ELF tại chỗ│  │[/]",
        "   [magenta]│ └──────────┘  └──────────────┘  └────────────┘  └───────────────┘  │[/]",
        "   [dim]│                                                                    │[/]",
        "   [yellow]├─[1c·1] BASELINE 1: ĐỔI CỜ GCC (lệnh: baselines — KHÔNG sửa C)[/][dim]      │[/]",
        "   [yellow]│ ┌──────────┐  ┌─────────────────────────────────────────────────┐[/][dim]  │[/]",
        "   [yellow]│ │source/*.c│─▶│GCC đổi cờ tối ưu (-O0/-O1/-O3/-Os, noinline)    │──┤[/]",
        "   [yellow]│ │(code gốc)│  │(Ai: GCC · Không sửa C · Ra: ELF *__compiler__)  │  │[/]",
        "   [yellow]│ └──────────┘  └─────────────────────────────────────────────────┘  │[/]",
        "   [dim]│                                                                    │[/]",
        "   [yellow]└─[1c·2] BASELINE 2: CÔNG CỤ METAME (lệnh: baselines — tráo ASM)[/][dim]     │[/]",
        "     [yellow]┌──────────┐  ┌──────────────┐  ┌───────────────────────────────┐[/][dim]  │[/]",
        "     [yellow]│source/*.c│─▶│GCC -O2 dịch  │─▶│MetaMe tráo lệnh ASM trong ELF │──┤[/]",
        "     [yellow]│(code gốc)│  │ra *__ORIGINAL│  │(Ai: MetaMe · Ra: *__metame__) │  │[/]",
        "     [yellow]└──────────┘  └──────────────┘  └───────────────────────────────┘  │[/]",
        "                                                                        [dim]▼[/]",
        "[bright_green]┌───────────────────────────────────────────────────────────────────────┴┐[/]",
        "[bright_green]│ STAGE 2 · KIỂM ĐỊNH CHỨC NĂNG & CỔNG LỌC (validate)                    │[/]",
        "[bright_green]│ • Đầu vào : Toàn bộ File chạy ELF (1a, 1b, 1c) + *__ORIGINAL + tests   │[/]",
        "[bright_green]│ • Xử lý   : C1(≠gốc) ➔ C2(ELF OK) ➔ C3(no crash) ➔ C4(Test) ➔ C5(Gate) │[/]",
        "[bright_green]│ • Đầu ra  : phase2_checklist.csv ➔ RETAIN (đi tiếp) | No-Op | DROP     │[/]",
        "[bright_green]└─────────────────┬──────────────────────────────────┬───────────────────┘[/]",
        "                  [dim]│ File ELF đạt RETAIN              │ File ELF đạt RETAIN[/]",
        "                  [dim]▼                                  ▼[/]",
        "[cyan]┌─────────────────────────────────┐[/]  [yellow]┌───────────────────────────────────┐[/]",
        "[cyan]│ STAGE 3a · SOI TĨNH ELF(analyze)│[/]  [yellow]│ STAGE 3b · SOI ĐỘNG CHẠY (analyze)│[/]",
        "[cyan]│ • Hỏi: Khung máy đổi thế nào?   │[/]  [yellow]│ • Hỏi: Gọi Linux có đổi không?    │[/]",
        "[cyan]│ • Đo : 8 số m1..m8 (Radare2)    │[/]  [yellow]│ • Đo : Chuỗi 3 lệnh strace (-ldso)│[/]",
        "[cyan]│ • Out: metrics.csv (Paper+Fixed)│[/]  [yellow]│ • Out: syscall_traces.csv         │[/]",
        "[cyan]└─────────────────┬───────────────┘[/]  [yellow]└──────────────────┬────────────────┘[/]",
        "                  [dim]│ metrics.csv                       │ syscall_traces.csv[/]",
        "                  [dim]└─────────────────┬─────────────────┘[/]",
        "                                    [dim]▼[/]",
        "[green]┌────────────────────────────────────────────────────────────────────────┐[/]",
        "[green]│ STAGE 4 · CHẤM ĐIỂM ĐỘ LỆCH, QUÉT YARA & BÁO CÁO (evaluate / report)   │[/]",
        "[green]│ • Đầu vào : metrics.csv + syscall_traces + kết quả test + *__ORIGINAL  │[/]",
        "[green]│ • Mục đích: (1) Quy 8 số m1..m8 thành điểm cách xa gốc (Euclid / Norm) │[/]",
        "[green]│             (2) Quét luật vân tay YARA (chuỗi & byte máy) xem có né ko │[/]",
        "[green]│             (3) So kè AI (1a/1b) vs Truyền thống (1c) ➔ vẽ Radar PNG   │[/]",
        "[green]│ • Đầu ra  : distance_matrix.csv, pairwise_*.csv, yara_detection.csv,   │[/]",
        "[green]│             radar_*.png, consolidated_evaluation.csv, FINAL_SUMMARY.md │[/]",
        "[green]└────────────────────────────────────────────────────────────────────────┘[/]",
    ]
    notes = [
        "• File chạy (ELF) là file chương trình Linux đã biên dịch từ mã C (tương đương .exe bên Windows). Mọi bài đo cấu trúc (m1..m8), syscall và YARA ở Stage 3–4 đều chạy trên file ELF.",
        "• Phạm vi an toàn (Requirement.md): 100% thực nghiệm trên 5 benchmark C lành tính (không tạo hay phát tán biến thể malware thật).",
        "• Mẫu lỗi biên dịch / sai kết quả test bị chặn ở Stage 2 Gate (DROP) — không bị gộp nhầm vào chỉ số đa dạng ở Stage 3–4.",
    ]

    detail_sections = [
        (
            "1. ELF là gì? Và trong Phase 1 (1a, 1b, 1c) AI đổi CÁI GÌ ➔ RA CÁI GÌ?",
            [
                (
                    "ELF là gì? (*__ORIGINAL)",
                    "Định nghĩa: ELF (Executable and Linkable Format) là file chương trình chạy trực tiếp trên Linux (tương đương file .exe ở Windows).\n"
                    "File gốc chuẩn: Khi biên dịch source/*.c bằng gcc -O2 -std=c99, ta thu được *__ORIGINAL trong binaries/ để làm mốc đo và kiểm tra cho toàn bộ biến thể.",
                ),
                (
                    "1a — LLM sửa Code C (generate ➔ validate)",
                    "Ai thay đổi: LLM (Qwen / DeepSeek / GPT...).\n"
                    "Đổi cái gì: Viết lại trực tiếp mã nguồn C theo 5 Focus + seed với 2 profile: `codegenome` (trực tiếp) và `cot_strict` (ép suy luận `<think>` + xuất `<manifest>` JSON + `<c_code>`).\n"
                    "Kiểm tra sơ bộ: Tự động chấm `schema_valid` & `sanity_ok` (hợp đồng I/O, từ khóa bắt buộc) trước khi lưu `variants/<ngày>/<model>/`; bước `validate` sau đó mới dịch GCC -O2 ra ELF.",
                ),
                (
                    "1b — LLM sửa Mã máy ASM (bin-llm, §5.3)",
                    "Ai thay đổi: LLM + công cụ đọc/vá nhị phân (`objdump` + Keystone/`rasm2`).\n"
                    "Đổi cái gì: KHÔNG đụng code C; dịch `*__ORIGINAL` trước, trích tối đa 8 hàm (`>= 3` lệnh), rồi yêu cầu LLM đề xuất JSON patch thay lệnh tại chỗ với 3 ràng buộc chặt:\n"
                    "  • Kích thước: `new_size <= old_size` (thiếu byte thì đệm `0x90` NOP; trùng byte gốc thì bỏ qua).\n"
                    "  • Vùng cấm & Cờ CPU: Không sửa `rip`, lệnh nhảy/gọi (`j*`, `call`, `ret`, `endbr64`), giữ đúng cờ `ZF/CF/SF/OF`.\n"
                    "Cơ chế Rollback & Lưu vết: Đóng file rồi chạy `test_binary` ngay sau từng patch — `pass` mới giữ (`applied`), lỗi là hoàn tác byte gốc (`rollback`), ghi audit vào `binary_llm_patches.jsonl`.",
                ),
                (
                    "1c·1 — Đổi cờ GCC (baselines — KHÔNG sửa code C, TẤT ĐỊNH)",
                    "Ai thay đổi: Trình biên dịch GCC (dịch nguyên file source/*.c, không sửa dòng code nào) so với bản gốc -O2.\n"
                    "Tính chất: Tất định (deterministic) — cùng source & GCC luôn ra ELF giống hệt nhau; đóng vai trò mốc sàn tối thiểu để tính `DivRatio` khi chưa có MetaMe.\n"
                    "-O0 (tắt tối ưu): Đẩy/đọc biến stack liên tục ➔ m1 & truy cập nhớ m5 tăng vọt.\n"
                    "-O1 (tối ưu nhẹ): Dọn code thừa cơ bản, ít gộp hàm ➔ giữ cấu trúc gần mã C gốc.\n"
                    "-O3 (tối đa tốc độ): Trải vòng lặp (unroll), vector SIMD & inline gắt ➔ đổi lệnh toán & m1.\n"
                    "-Os (nén kích thước): Tắt phép tối ưu làm phình mã ➔ nén m1, đổi bố cục gọi hàm.\n"
                    "-O2 -fno-inline: Giống -O2 nhưng CẤM gộp thân hàm con ➔ giữ riêng lệnh call, đổi rõ m6 & m2/m4.\n"
                    "Sinh ra gì: Các file ELF *__compiler__* làm mốc đối chứng.",
                ),
                (
                    "1c·2 — Công cụ MetaMe (baselines — tráo ASM, NGẪU NHIÊN)",
                    "Ai thay đổi: Công cụ MetaMe (không dùng LLM).\n"
                    "Đổi cái gì: Lấy ELF `*__ORIGINAL` (hoặc `-no-pie` nếu cần) rồi tráo ngẫu nhiên các lệnh ASM tương đương tại chỗ bên trong mã máy (mặc định 3 biến thể `v1..v3` khác nhau mỗi lần chạy).\n"
                    "Vai trò: Làm mẫu chuẩn chính (`ref`) để tính `DivRatio` và đối chứng trực tiếp ở cùng mức nhị phân với `1b`.\n"
                    "Sinh ra gì: Các file ELF `*__metame__*` trong `binaries/`.",
                ),
            ],
            "bold bright_green",
        ),
        (
            "2. Stage 2 (validate): Quy trình Gate C1..C5 lọc biến thể đạt chuẩn",
            [
                (
                    "C1–C2 · Đầu vào & Biên dịch kiểm tra định dạng",
                    "Đầu vào: variants/**/*.c (gắn bước GCC -O2 dịch sang ELF), ELF từ 1b/1c, và *__ORIGINAL.\n"
                    "C1 (Khác gốc): Kiểm tra SHA-256 & mã nguồn xem có khác *__ORIGINAL không (trùng thì gắn RETAIN (No-Op)).\n"
                    "C2 (Hợp lệ): Kiểm tra biên dịch GCC -O2 không lỗi (1a) hoặc file ELF hợp lệ (1b/1c).",
                ),
                (
                    "C3–C5 · Chạy Test Suite & Đóng cổng lọc",
                    "C3 (Ổn định): Thực thi thử nghiệm không crash/segfault hay timeout.\n"
                    "C4 (Đúng ngữ nghĩa): Chạy test thật (9 ca calcolatrice, AES roundtrip, HTTP CRUD cổng 8888 rest_api, stdout chuẩn algorithms/simple_add).\n"
                    "C5 (Phân loại): Gắn RETAIN (cho qua Stage 3/4) hoặc DROP (loại khỏi đánh giá độ lệch).",
                ),
            ],
            "bold bright_cyan",
        ),
        (
            "3. Stage 3 (analyze): Trích xuất đặc trưng Tĩnh & Động ĐỂ LÀM GÌ & TẠI SAO?",
            [
                (
                    "Stage 3a — Soi cấu trúc tĩnh của file ELF bằng Radare2 (metrics_r2.py)",
                    "Làm để gì: Đọc mã máy bên trong file ELF khi chưa cần chạy ('khám giải phẫu' bề ngoài) xem cấu trúc code máy đã khác bản gốc tới đâu.\n"
                    "Tại sao chọn 8 số m1..m8: Bộ 8 số này tóm gọn 4 góc nhìn cốt lõi mà phân tích mã độc thường soi trên một chương trình.\n"
                    "Độ dài & tỷ lệ 4 loại lệnh (m1..m5): m1 = tổng số lệnh; m2..m5 = % lệnh rẽ nhánh/gọi hàm, chuyển dữ liệu, tính toán, và đọc-ghi RAM (thay đổi kiểu vòng lặp/con trỏ sẽ làm 4 tỷ lệ này dịch chuyển).\n"
                    "Hàm, độ rối & thư viện (m6..m8): m6 = số hàm tự viết; m7 = độ phức tạp rẽ nhánh (Cyclomatic Complexity — đo mức lắt léo if/loop); m8 = số hàm mượn từ thư viện ngoài (printf, AES, socket — khó che giấu nhất).\n"
                    "Paper Mode vs Fixed Mode: Paper Mode dùng lệnh pdj quét cố định 256 byte nên đếm dư sang vùng khác (phóng đại m1 lên 1.2x–5.1x) & nhận nhầm tên lệnh; Fixed Mode dùng pdfj đếm đúng ranh giới từng hàm và phân loại chuẩn xác.\n"
                    "Đầu ra: metrics.csv lưu cả 2 chế độ cho từng file ELF đạt RETAIN.",
                ),
                (
                    "Stage 3b — Soi hành vi lúc chạy bằng strace (tracer_strace.py)",
                    "Syscall là gì: Là các yêu cầu bắt buộc chương trình phải gọi xuống hệ điều hành Linux để làm việc thật (mở file, đọc/ghi, xin RAM, mở mạng).\n"
                    "Làm để gì: Dù code C hay lệnh ASM bị biến đổi cỡ nào, muốn thực thi đúng thì vẫn phải gọi OS; bước này kiểm tra biến thể có bị hệ thống giám sát hành vi (EDR) nhận ra không.\n"
                    "Tại sao gom cụm 3 lệnh (3-gram) + Cosine: Để giữ trình tự thói quen (ví dụ mở file ➔ đọc ➔ đóng), rồi quy ra điểm giống nhau từ 0 đến 1 so với bản gốc (1.000 = hành vi y hệt).\n"
                    "Tại sao tách Cos(Raw) và Cos(App): Lúc mới khởi động file ELF, Linux chạy bộ nạp thư viện chung (ld.so/libc) chiếm 60–83% syscall; Cos(App) trừ bớt phần khởi động chung đó để phản ánh đúng hành vi thật của bài test.\n"
                    "Đầu ra: syscall_traces.csv.",
                ),
            ],
            "bold bright_yellow",
        ),
        (
            "4. Stage 4 (evaluate / report): Chấm điểm khác biệt & Kiểm tra né luật YARA",
            [
                (
                    "distance.py & visualizer.py · Khoảng cách gốc, Pairwise & DivRatio",
                    "Làm để gì: Gộp bộ 8 số m1..m8 thành khoảng cách so với `*__ORIGINAL` (`distance_matrix.csv`), tính tỷ lệ `DivRatio` = khoảng cách biến thể / khoảng cách trung bình của `MetaMe` (hoặc `gcc-O1` nếu chưa có MetaMe), rồi vẽ biểu đồ Radar 8 trục.\n"
                    "Distance to Original vs Pairwise Matrix: `distance_matrix.csv` đo độ xa so với bản gốc; còn `pairwise_matrix_<benchmark>.csv` đo khoảng cách chuẩn hóa từng cặp **giữa các biến thể với nhau** để kiểm tra LLM qua nhiều Focus/Seed có tự đa dạng hay bị lặp một khuôn.\n"
                    "Tại sao phải thêm Fixed Norm & No-m1 Norm: Riêng `m1` (tổng số lệnh) lớn hàng trăm/ngàn còn `m2..m5` chỉ là % (`0..100`). Nếu cộng thẳng thô (Paper Raw), chênh lệch `m1` chiếm 50–99.9% điểm số (`m1 Dom%`), khiến code dài hơn bị hiểu nhầm là biến hình giỏi hơn.\n"
                    "Cách khắc phục công bằng: `Fixed Norm` chuẩn hóa Min-Max từng chương trình về `[0, 1]`; `No-m1 Norm` bỏ hẳn `m1` để chấm thuần cấu trúc `m2..m8`; `Cosine` đo độ lệch hướng của vector 8 chiều.\n"
                    "Đầu ra: distance_matrix.csv, pairwise_matrix_*.csv, radar_*.png, divergence_comparison.png.",
                ),
                (
                    "yara_eval.py & reporter.py · Quét 'vân tay' YARA & Tổng hợp báo cáo",
                    "YARA là gì: Là công cụ nhận diện phần mềm độc hại dựa trên bộ luật tìm 'vân tay' cố định — ví dụ chuỗi thông báo/tên đặc trưng (String) hoặc chuỗi byte mã máy (Byte) bên trong file.\n"
                    "Tại sao kiểm tra tới 4 chế độ YARA + SHA-256: Đổi hash SHA-256 (chỉ cần sửa 1 byte hay tên file là đổi 100%) không chứng minh được né diệt virus. Bài báo đặt luật kiểu Strict (AND: phải khớp HẾT chuỗi mới bắt) nên biến thể dễ báo 'né thành công'.\n"
                    "Thực tế phòng thủ dùng gì: Trích từ *__ORIGINAL (tự kiểm tra bắt được bản gốc 100%) rồi quét thêm luật OR (chỉ cần sót 1 chuỗi là vẫn bị bắt) và quét cả cửa sổ byte mã máy (Byte Strict / Byte OR) để kiểm chứng né thật hay không.\n"
                    "Đầu ra: yara_detection.csv, consolidated_evaluation.csv, FINAL_SUMMARY.md.",
                ),
            ],
            "bold bright_magenta",
        ),
        (
            "5. Phản biện, Matched Subset & Lưu vết Checkpoint / Resume",
            [
                (
                    "Threats to Validity · Giới hạn cần nêu khi báo cáo",
                    "Toy Benchmark vs Malware thật: 5 chương trình C lành tính thiếu các kỹ thuật thực chiến của malware (packing, anti-debug, API hashing, giao tiếp C2), nên tỷ lệ né ở toy benchmark không suy ra trực tiếp sang malware ngoài thực tế.\n"
                    "Hạn chế của Test Suite (`test_binary`): Vượt qua bộ test hữu hạn chứng minh bảo toàn hành vi trên các ca đã kiểm thử, nhưng không phải chứng minh hình thức (formal equivalence) cho mọi đầu vào ngoài test.\n"
                    "Matched Subset (Chống nhiễu biến): Không gộp mù số trung bình nếu lệch tập benchmark hoặc khác model/profile — `reporter.py` tự tính `matched_sources` và tách bảng theo từng ô `Method × Model × Prompt`.",
                ),
                (
                    "Lưu vết dữ liệu & Nơi chạy (Cloud / API vs WSL Offline)",
                    "Phase 1a (`generate`): Cần API/Kaggle GPU, lưu tại `variants/<ngày>/<model>/` & `variants/metadata.jsonl` (tự động skip file `.c` đã có khi resume).\n"
                    "Phase 1b (`bin-llm`): Chạy trên ELF ở WSL/Kaggle, lưu log & checkpoint từng mẫu tại `results/binary_llm_patches.jsonl`.\n"
                    "Phase 1c (`baselines`) & Stage 2–4: Chạy **100% offline** trong WSL (GCC, MetaMe, Radare2, `strace`, YARA); kết quả cuối lưu tách theo từng bản chụp tại `results/<timestamp>/FINAL_SUMMARY.md`.",
                ),
            ],
            "bold white",
        ),
    ]

    body = "\n".join(diagram_lines) + "\n\n[dim]" + "\n".join(notes) + "[/]"
    console.print()
    console.print(Panel(body, title="[bold cyan]SƠ ĐỒ LUỒNG DỮ LIỆU & PHẢN BIỆN THỰC NGHIỆM (NEXT-GEN METAMORPHISM)[/]",
                        border_style="cyan", box=box.ROUNDED))
    render_legend_sections(console, "GIẢI THÍCH CHI TIẾT CƠ CHẾ TỪNG GIAI ĐOẠN (COPPOLINO ET AL., KBS 2026)", detail_sections)
    return 0


def render_benchmark_guide(
    console,
    source_dir: str,
    tests_dir: str,
    prompts_dir: str,
    binaries_dir: str,
    results_dir: str,
) -> int:
    """Render benchmark inventory, contracts, paper rationale, and transformation focuses."""
    from rich import box
    from rich.table import Table

    contracts_path = os.path.join(prompts_dir, "contracts", "benchmarks.json")
    contracts = {}
    if os.path.exists(contracts_path):
        try:
            with open(contracts_path, "r", encoding="utf-8") as f:
                contracts = json.load(f)
        except Exception:
            contracts = {}

    focuses_path = os.path.join(prompts_dir, "focuses", "codegenome.json")
    focuses = {}
    if os.path.exists(focuses_path):
        try:
            with open(focuses_path, "r", encoding="utf-8") as f:
                focuses = json.load(f)
        except Exception:
            focuses = {}

    ck_rows = _read_csv_safe(os.path.join(results_dir, "phase2_checklist.csv"))
    r2_rows = _read_csv_safe(os.path.join(results_dir, "metrics.csv"))
    bin_names = set()
    if os.path.isdir(binaries_dir):
        for p in glob.glob(os.path.join(binaries_dir, "**", "*"), recursive=True):
            if os.path.isfile(p):
                bin_names.add(os.path.basename(p))

    c_files = sorted(glob.glob(os.path.join(source_dir, "*.c")))
    c_files = [p for p in c_files if os.path.basename(p) != "testapi.c"]
    if not c_files:
        console.print(f"[yellow]Thư mục {source_dir} hiện chưa có file benchmark .c nào.[/]")
        return 1

    # Order Paper Core first, then Extras
    order_rank = {"calcolatrice": 0, "rest_api": 1, "crypto_aes": 2, "algorithms": 3, "simple_add": 4}
    c_files.sort(key=lambda p: (order_rank.get(os.path.basename(p)[:-2], 99), os.path.basename(p)))

    tbl = Table(
        title="TỔNG QUAN BỘ BENCHMARK C LÀNH TÍNH & HỢP ĐỒNG KIỂM THỬ (NEXT-GEN)",
        box=box.ROUNDED,
        header_style="bold cyan",
        padding=(0, 1),
    )
    tbl.add_column("Benchmark", style="bold white", no_wrap=True)
    tbl.add_column("Vai trò", style="magenta")
    tbl.add_column("LOC", justify="right", no_wrap=True)
    tbl.add_column("Cờ GCC", style="cyan")
    tbl.add_column("Test Suite")
    tbl.add_column("Gate / R2", justify="center", no_wrap=True)

    short_roles = {
        "calcolatrice": "Paper #1",
        "rest_api": "Paper #2",
        "crypto_aes": "Paper #3",
        "algorithms": "Extra (CG)",
        "simple_add": "Extra (CG)",
    }

    for cf in c_files:
        fname = os.path.basename(cf)
        stem = fname[:-2]
        loc = _count_effective_loc(cf)
        ct = contracts.get(stem, contracts.get("_default", {}))
        cflags = " ".join(ct.get("compile_flags", ["-O2", "-std=c99"]))

        t_json = os.path.join(tests_dir, f"{stem}.json")
        if os.path.exists(t_json):
            try:
                with open(t_json, "r", encoding="utf-8") as tf:
                    t_lbl = f"{len(json.load(tf))} cases (.json)"
            except Exception:
                t_lbl = "JSON test"
        elif stem == "crypto_aes":
            t_lbl = "3 cases (AES)"
        elif stem == "rest_api":
            t_lbl = "6 cases (HTTP)"
        else:
            t_lbl = "Weak fallback"

        has_orig = (f"{stem}__ORIGINAL" in bin_names) or (f"{stem}__ORIGINAL.exe" in bin_names)
        src_ck = [r for r in ck_rows if r.get("source") == stem]
        ret_n = sum(1 for r in src_ck if str(r.get("c5_gate", "")).startswith("RETAIN"))
        drp_n = sum(1 for r in src_ck if r.get("c5_gate") == "DROP")
        r2_n = sum(1 for r in r2_rows if r.get("source") == stem)
        if src_ck or r2_n:
            st_lbl = f"[green]R:{ret_n}[/]/[red]D:{drp_n}[/] | {r2_n}"
        elif has_orig:
            st_lbl = "[cyan]ORIG[/]"
        else:
            st_lbl = "[dim]-[/]"

        tbl.add_row(fname, short_roles.get(stem, "Custom"), str(loc), cflags, t_lbl, st_lbl)

    console.print()
    console.print(tbl)

    # Focus table
    if focuses:
        f_tbl = Table(
            title="CHIẾN LƯỢC BIẾN ĐỔI 5 FOCUS & TÁC ĐỘNG DỰ KIẾN LÊN CHỈ SỐ m1..m8",
            box=box.ROUNDED,
            header_style="bold yellow",
            padding=(0, 1),
        )
        f_tbl.add_column("Focus", style="bold yellow", justify="center", width=8, no_wrap=True)
        f_tbl.add_column("Mô tả trong Prompt", style="white")
        f_tbl.add_column("Tác động lên m1..m8 & Rủi ro Phase 2", style="cyan")
        for fid in sorted(focuses.keys(), key=lambda x: (0, int(x)) if str(x).isdigit() else (1, str(x))):
            f_tbl.add_row(
                f"f{fid}",
                str(focuses[fid]),
                FOCUS_METRIC_EFFECTS.get(str(fid), "Biến đổi cấu trúc mã nguồn giữ nguyên hành vi I/O."),
            )
        console.print()
        console.print(f_tbl)

    sec1_items = []
    for cf in c_files:
        stem = os.path.basename(cf)[:-2]
        meta = BENCHMARK_PAPER_ROLES.get(stem, {"role": "Custom", "paper_desc": "Chương trình C bổ sung.", "paper_stats": "-"})
        ct = contracts.get(stem, {})
        io_note = f" Hợp đồng I/O: {ct.get('inputs', 'Chuẩn CLI/stdin.')} | Kết quả gốc trong paper: {meta['paper_stats']}" if ct else ""
        sec1_items.append((f"{stem}.c ({meta['role']})", meta["paper_desc"] + io_note))

    sec2_items = [
        ("Phủ dải độ phức tạp & syscall từ đơn giản đến mạng/mật mã", "Software #1 (calcolatrice) gần như chỉ có số học + stdio nên dễ quan sát thay đổi instruction mix và thử nghiệm mức Binary. Software #2 (rest_api) kiểm chứng khả năng bảo toàn giao thức HTTP/socket bất đồng bộ. Software #3 (crypto_aes) kiểm chứng luồng I/O file + thuật toán AES-256-CBC (tương đồng cấu trúc ransomware nhưng vô hại)."),
        ("Khắc phục điểm yếu test tự sinh của repo CodeGenome gốc", "Repo gốc tự sinh test quá yếu (chạy không tham số với stdin giả 'test input'). Ở Next-Gen, mỗi benchmark đều có hợp đồng test chặt trong tests/*.json và tester.py (kiểm tra cả mã hóa/giải mã roundtrip và HTTP CRUD thật trên cổng 8888)."),
        ("Vai trò của Dual Prompt Profiles (codegenome vs cot_strict)", "Profile 'codegenome' tái lập đúng prompt ngắn của repo tác giả. Profile 'cot_strict' áp dụng Chain-of-Thought (<think> từng bước, §3.2 paper) kèm ràng buộc I/O/header từ benchmarks.json để đo chênh lệch Pass% Phase 2 và độ đa dạng cấu trúc."),
    ]
    sec3_items = [
        ("Tại sao không dùng mẫu Alina-POS thật?", "Theo ranh giới đạo đức nghiên cứu (Requirement.md), pipeline KHÔNG sinh biến thể từ malware thật. Thay vào đó, Stage 4 tự động trích rule YARA (chuỗi + byte .text) từ từng bản *__ORIGINAL để kiểm chứng lập luận Algorithm 1 & Fig. 5 một cách an toàn."),
        ("Tại sao phải chạy thêm '3c baselines'?", "Chỉ chạy LLM thôi chưa đủ: paper so sánh LLM với MetaMe, còn phản biện chỉ ra việc đổi cờ GCC (-O0/-O1/-O3/-Os) cũng thay đổi mạnh m1..m8. Chạy đủ 1a + 1c (và 1b nếu muốn thăm dò ASM) mới cho phép tính DivRatio và so sánh công bằng."),
    ]

    render_legend_sections(
        console,
        "GIẢI THÍCH CHI TIẾT DỮ LIỆU BENCHMARK & CHIẾN LƯỢC BIẾN ĐỔI",
        [
            ("1. Đặc tính từng benchmark trong source/ (Paper §4.4 & CodeGenome)", sec1_items, "bold bright_green"),
            ("2. Vì sao thiết kế bộ benchmark, test contract & prompt như vậy?", sec2_items, "bold bright_cyan"),
            ("3. Giới hạn an toàn & lưu ý khi thiết kế thực nghiệm", sec3_items, "bold bright_yellow"),
        ],
    )
    return 0


def _fmt_val(val, fmt: str = "", default: str = "-") -> str:
    if val is None or val == "":
        return default
    if isinstance(val, float) and val != val:  # NaN
        return default
    if not fmt:
        return str(val)
    try:
        return format(float(val), fmt)
    except Exception:
        return str(val)


def render_inspect_samples(
    console,
    source_dir: str,
    variants_dir: str,
    results_dir: str,
    query: Optional[str] = None,
    source_filter: Optional[str] = None,
    method_filter: Optional[str] = None,
    gate_filter: Optional[str] = None,
    interactive: bool = True,
) -> int:
    """Inspect individual variants/baselines across Phase 1 (diff), Phase 2 (C1..C5), Phase 3 (R2/strace), and Phase 4 (Distance/YARA)."""
    from rich import box
    from rich.panel import Panel
    from rich.prompt import Prompt
    from rich.table import Table

    ck_rows = _read_csv_safe(os.path.join(results_dir, "phase2_checklist.csv"))
    eval_rows = _read_csv_safe(os.path.join(results_dir, "consolidated_evaluation.csv"))
    if not eval_rows:
        eval_rows = _read_csv_safe(os.path.join(results_dir, "metrics.csv"))
    dist_rows = _read_csv_safe(os.path.join(results_dir, "distance_matrix.csv"))
    strace_rows = _read_csv_safe(os.path.join(results_dir, "syscall_traces.csv"))
    yara_rows = _read_csv_safe(os.path.join(results_dir, "yara_detection.csv"))
    test_rows = _read_csv_safe(os.path.join(results_dir, "test_status.csv"))

    ck_map = {r.get("sample", ""): r for r in ck_rows if r.get("sample")}
    eval_map = {r.get("binary", ""): r for r in eval_rows if r.get("binary")}
    dist_map = {r.get("binary", ""): r for r in dist_rows if r.get("binary")}
    st_map = {r.get("binary", ""): r for r in strace_rows if r.get("binary")}
    ya_map = {r.get("binary", ""): r for r in yara_rows if r.get("binary")}
    ts_map = {r.get("binary", ""): r for r in test_rows if r.get("binary")}

    # Map variant .c files by stem
    var_map: Dict[str, str] = {}
    if os.path.isdir(variants_dir):
        for p in sorted(glob.glob(os.path.join(variants_dir, "**", "*.c"), recursive=True)):
            stem = os.path.basename(p)[:-2]
            if stem not in var_map or os.path.dirname(os.path.abspath(p)) == os.path.abspath(variants_dir):
                var_map[stem] = p

    all_names = sorted(
        set(eval_map.keys()) | set(ck_map.keys()) | set(var_map.keys()),
        key=lambda n: (n.split("__")[0], 0 if "__ORIGINAL" in n else 1, n),
    )
    if not all_names:
        console.print("[yellow]Chưa có artifact/mẫu nào trong results/ hoặc variants/ để soi chi tiết.[/]")
        return 1

    records = []
    for name in all_names:
        ev = eval_map.get(name, {})
        ck = ck_map.get(name, {})
        ds = dist_map.get(name, {})
        st = st_map.get(name, {})
        ya = ya_map.get(name, {})
        ts = ts_map.get(name, {})

        src_name = ev.get("source") or ck.get("source") or name.split("__")[0]
        method = ck.get("method") or ev.get("type") or ("LLM_SOURCE" if name in var_map else "UNKNOWN")
        gate = ck.get("c5_gate") or ("BASELINE" if "__ORIGINAL" in name else "-")

        if source_filter and src_name.lower() != source_filter.lower():
            continue
        if method_filter and method_filter.lower() not in method.lower():
            continue
        if gate_filter and gate_filter.lower() not in gate.lower():
            continue

        records.append({
            "name": name,
            "source": src_name,
            "method": method,
            "gate": gate,
            "ck": ck,
            "ev": ev,
            "ds": ds,
            "st": st,
            "ya": ya,
            "ts": ts,
            "var_path": var_map.get(name),
        })

    if not records:
        console.print("[yellow]Không có mẫu nào khớp bộ lọc đã chọn.[/]")
        return 1

    def _show_detail(rec: dict) -> None:
        name = rec["name"]
        src_name = rec["source"]
        ck = rec["ck"]
        ev = rec["ev"]
        ds = rec["ds"] or ev
        st = rec["st"] or ev
        ya = rec["ya"] or ev
        ts = rec["ts"]
        base_ev = eval_map.get(f"{src_name}__ORIGINAL", {})

        header_lines = [
            f"[bold white]Mẫu:[/] [bold cyan]{name}[/]  |  [bold white]Benchmark:[/] [green]{src_name}.c[/]  |  [bold white]Method:[/] [magenta]{rec['method']}[/]",
        ]
        if ck:
            header_lines.append(
                f"[bold white]Phase 2 Gate:[/] [bold]{ck.get('c5_gate', '-')}[/] "
                f"(C1={ck.get('c1_diff', '-')}, C2={ck.get('c2_build_elf', '-')}, "
                f"C3={ck.get('c3_stability', '-')}, C4={ck.get('c4_functional', '-')}) — [dim]{ck.get('detail', '')}[/]"
            )
        elif ts:
            header_lines.append(
                f"[bold white]Functional Test:[/] {ts.get('status', '-')} ({ts.get('passed', '-')}/{ts.get('total', '-')})"
            )
        console.print(Panel("\n".join(header_lines), title="[bold cyan]CHI TIẾT MẪU (NEXT-GEN INSPECTOR)[/]", box=box.ROUNDED, border_style="cyan"))

        # 1. Source diff preview if .c variant exists
        orig_c_path = os.path.join(source_dir, f"{src_name}.c")
        var_c_path = rec.get("var_path")
        if var_c_path and os.path.exists(var_c_path) and os.path.exists(orig_c_path):
            with open(orig_c_path, "r", encoding="utf-8", errors="replace") as f:
                orig_lines = f.read().splitlines()
            with open(var_c_path, "r", encoding="utf-8", errors="replace") as f:
                var_lines = f.read().splitlines()
            diff_lines = list(difflib.unified_diff(
                orig_lines, var_lines,
                fromfile=f"source/{src_name}.c",
                tofile=os.path.basename(var_c_path),
                lineterm="",
                n=2,
            ))
            loc_o = _count_effective_loc(orig_c_path)
            loc_v = _count_effective_loc(var_c_path)
            if not diff_lines:
                console.print(f"[yellow]• Diff mã nguồn C:[/] Giống hệt bản gốc ({loc_v} LOC hiệu dụng).")
            else:
                preview = "\n".join(diff_lines[:32])
                more = f"\n... (+{len(diff_lines) - 32} dòng diff nữa)" if len(diff_lines) > 32 else ""
                console.print(Panel(
                    f"[dim]LOC hiệu dụng: gốc={loc_o} ➔ biến thể={loc_v} | File: {var_c_path}[/]\n\n{preview}{more}",
                    title="[bold green]Phase 1a · So sánh Diff Mã Nguồn C[/]",
                    box=box.ROUNDED,
                    border_style="green",
                ))

        # 2. Static metrics (ORIGINAL vs Paper vs Fixed)
        if ev and ("fixed_m1" in ev or "paper_m1" in ev):
            m_tbl = Table(box=box.ROUNDED, title="[bold cyan]Phase 3a · Vector 8 Chỉ Số Tĩnh (So sánh Gốc vs Paper Mode vs Fixed Mode)[/]")
            m_tbl.add_column("Chỉ số", style="bold white")
            m_tbl.add_column("ORIGINAL (Fixed)", justify="right", style="dim")
            m_tbl.add_column("Biến thể (Fixed)", justify="right", style="green")
            m_tbl.add_column("Biến thể (Paper pdj)", justify="right", style="yellow")
            m_tbl.add_column("Ý nghĩa", style="dim")

            metric_defs = [
                ("m1 (Code Size)", "fixed_m1", "paper_m1", "Tổng số lệnh (Fixed dùng pdfj, Paper dùng pdj 256B)"),
                ("m2 (Control Flow %)", "fixed_m2", "paper_m2", "% jmp/cjmp/call/ret"),
                ("m3 (Data Move %)", "fixed_m3", "paper_m3", "% mov/lea/push/pop"),
                ("m4 (Arithmetic %)", "fixed_m4", "paper_m4", "% lệnh số học/logic"),
                ("m5 (Memory Ops %)", "fixed_m5", "paper_m5", "% lệnh truy cập bộ nhớ '['"),
                ("m6 (Functions)", "fixed_m6", "paper_m6", "Số hàm người dùng"),
                ("m7 (Cyclomatic CC)", "fixed_m7", "paper_m7", "Tổng độ phức tạp vòng Σ(E-N+2)"),
                ("m8 (Static Imports)", "fixed_m8", "paper_m8", "Số hàm import tĩnh"),
            ]
            for label, fk, pk, desc in metric_defs:
                m_tbl.add_row(
                    label,
                    _fmt_val(base_ev.get(fk), ".2f" if fk in ("fixed_m2", "fixed_m3", "fixed_m4", "fixed_m5") else ".0f"),
                    _fmt_val(ev.get(fk), ".2f" if fk in ("fixed_m2", "fixed_m3", "fixed_m4", "fixed_m5") else ".0f"),
                    _fmt_val(ev.get(pk), ".2f" if pk in ("paper_m2", "paper_m3", "paper_m4", "paper_m5") else ".0f"),
                    desc,
                )
            console.print(m_tbl)

        # 3. Dynamic strace, Distance & YARA
        detail_blocks = []
        if ds and ("paper_euclid_raw" in ds or "fixed_euclid_norm" in ds):
            raw_dr = ds.get("div_ratio_vs_baseline_raw")
            raw_df = ds.get("div_ratio_vs_baseline_fixed")
            div_r = f"{float(raw_dr):.2f}x" if raw_dr not in (None, "") and float(raw_dr) > 0 else "-"
            div_f = f"{float(raw_df):.2f}x" if raw_df not in (None, "") and float(raw_df) > 0 else "-"
            div_txt = f"{div_r}/{div_f}" if (div_r != "-" or div_f != "-") else "- (chưa chạy baseline 3c)"
            detail_blocks.append(
                f"[bold cyan]Phase 4a · Khoảng cách cấu trúc:[/] "
                f"PaperRaw=[yellow]{_fmt_val(ds.get('paper_euclid_raw'), '.2f')}[/] (m1 Dom={_fmt_val(ds.get('paper_m1_dominance_pct'), '.1f')}%) | "
                f"FixedNorm=[green]{_fmt_val(ds.get('fixed_euclid_norm'), '.3f')}[/] | "
                f"No-m1=[bold green]{_fmt_val(ds.get('fixed_euclid_norm_no_m1'), '.3f')}[/] | "
                f"Cosine={_fmt_val(ds.get('fixed_cosine_dist'), '.3f')} | DivRatio(R/F)={div_txt}"
            )
        if st and "total_syscalls" in st:
            detail_blocks.append(
                f"[bold yellow]Phase 3b · strace Syscalls:[/] "
                f"Total={st.get('total_syscalls', '-')} | App={st.get('app_syscalls_after_loader', '-')} "
                f"(Loader={_fmt_val(st.get('loader_noise_pct'), '.1f')}%) | "
                f"Cos(Raw)={_fmt_val(st.get('ngram_3_similarity_to_base'), '.3f')} | "
                f"Cos(App)={_fmt_val(st.get('ngram_3_cosine_app_only'), '.3f')}"
            )
        if ya and ("strict_detected" in ya or "or_critique_detected" in ya):
            rules_hit = ya.get("matched_rules") or "(Không khớp rule nào)"
            detail_blocks.append(
                f"[bold magenta]Phase 4b · YARA & Hash:[/] "
                f"Hash≠={ev.get('hash_changed_vs_base', '-')} | "
                f"Str_Strict={ya.get('strict_detected', '-')} | Str_OR={ya.get('or_critique_detected', '-')} | "
                f"Byte_Strict={ya.get('byte_strict_detected', '-')} | Byte_OR={ya.get('byte_or_detected', '-')} | "
                f"Matched=[dim]{rules_hit}[/]"
            )
        if detail_blocks:
            console.print(Panel("\n".join(detail_blocks), title="[bold yellow]Tóm tắt Dynamic & Evasion[/]", box=box.ROUNDED, border_style="yellow"))

    # Direct match if query provided
    if query is not None:
        q = str(query).strip()
        picked = None
        if q.isdigit() and 1 <= int(q) <= len(records):
            picked = records[int(q) - 1]
        else:
            for r in records:
                if r["name"].lower() == q.lower():
                    picked = r
                    break
            if picked is None:
                matches = [r for r in records if q.lower() in r["name"].lower()]
                if len(matches) == 1:
                    picked = matches[0]
                elif matches:
                    records = matches
        if picked is not None:
            _show_detail(picked)
            return 0

    def _print_list(rows: List[dict]) -> None:
        tbl = Table(box=box.ROUNDED, title=f"[bold cyan]DANH SÁCH MẪU ĐỂ SOI CHI TIẾT ({len(rows)} mẫu)[/]", padding=(0, 1))
        tbl.add_column("#", style="bold yellow", justify="right", no_wrap=True)
        tbl.add_column("Mẫu", style="bold white", no_wrap=True)
        tbl.add_column("Method", style="cyan", no_wrap=True)
        tbl.add_column("Gate", justify="center", no_wrap=True)
        tbl.add_column("FixN / No-m1", justify="right", no_wrap=True)
        tbl.add_column("YARA (S/OR | B:S/OR)", justify="center", no_wrap=True)

        show_rows = rows[:60]
        for idx, rec in enumerate(show_rows, 1):
            ds = rec["ds"] or rec["ev"]
            ya = rec["ya"] or rec["ev"]
            fn = _fmt_val(ds.get("fixed_euclid_norm"), ".3f")
            nm1 = _fmt_val(ds.get("fixed_euclid_norm_no_m1"), ".3f")
            if "strict_detected" in ya and ya.get("strict_detected") not in (None, ""):
                s_h = "D" if str(ya.get("strict_detected")).lower() == "true" else "E"
                o_h = "D" if str(ya.get("or_critique_detected")).lower() == "true" else "E"
                bs_h = "D" if str(ya.get("byte_strict_detected")).lower() == "true" else ("E" if ya.get("byte_strict_detected") not in (None, "") else "-")
                bo_h = "D" if str(ya.get("byte_or_detected")).lower() == "true" else ("E" if ya.get("byte_or_detected") not in (None, "") else "-")
                y_str = f"{s_h}/{o_h} | {bs_h}/{bo_h}"
            else:
                y_str = "-"
            tbl.add_row(str(idx), rec["name"], rec["method"], rec["gate"], f"{fn} / {nm1}", y_str)
        console.print(tbl)
        if len(rows) > 60:
            console.print(f"[dim]Đang hiển thị 60/{len(rows)} mẫu đầu. Dùng bộ lọc hoặc nhập tên mẫu trực tiếp (vd: 'inspect calcolatrice__qwen2.5-coder-7b__f4__s42__cot').[/]")
        console.print("[dim]Chú thích YARA: D = Detected (bị bắt), E = Evaded (né được).[/]")

    _print_list(records)
    if not interactive:
        return 0

    while True:
        ans = Prompt.ask("Nhập số # hoặc tên mẫu để xem chi tiết ([dim]'0' để quay lại[/])", default="0").strip()
        if ans in ("0", "back", "b", "q", "exit", ""):
            break
        picked = None
        if ans.isdigit() and 1 <= int(ans) <= len(records):
            picked = records[int(ans) - 1]
        else:
            for r in records:
                if r["name"].lower() == ans.lower():
                    picked = r
                    break
            if picked is None:
                sub = [r for r in records if ans.lower() in r["name"].lower()]
                if len(sub) == 1:
                    picked = sub[0]
                elif sub:
                    _print_list(sub)
                    continue
        if picked is None:
            console.print(f"[yellow]Không tìm thấy mẫu khớp '{ans}'.[/]")
            continue
        _show_detail(picked)
    return 0
