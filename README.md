# DSA Group Project – Topic 10 / Đồ án nhóm CTDL&GT – Đề tài 10

**Analysis and Visualization of Sorting and Searching on Big Data**
**Phân tích và trực quan hóa các thuật toán sắp xếp và tìm kiếm trên dữ liệu lớn**

| | |
|---|---|
| Course / Môn học | Data Structures and Algorithms / Cấu trúc dữ liệu và giải thuật (INT1306_CLC), 3 credits |
| Class / Lớp | INT1306_CLC_02-01 |
| Semester / Học kỳ | Semester 1, 2026-2027 |
| Institute / Trường | Posts and Telecommunications Institute of Technology (PTIT), Ho Chi Minh City campus |
| Languages / Ngôn ngữ | C++17 (core) + Python 3.10+ (data, analysis, visualization) – both mandatory / cả hai đều bắt buộc |
| Topic difficulty / Độ khó | ★ (basic). Bonus points come from extensions + pybind11 / Điểm cộng đến từ phần mở rộng + pybind11 |

---

## 1. Overview / Tổng quan

**VI:** Mỗi năm có khoảng 1 triệu bản ghi điểm thi tốt nghiệp THPT. Hệ thống tra cứu điểm và xét tuyển phải sắp xếp, lọc và tìm kiếm thật nhanh. Nhóm xây dựng một thư viện sắp xếp/tìm kiếm **tự cài đặt bằng C++** và một bộ công cụ **Python** để sinh dữ liệu, đo hiệu năng, vẽ biểu đồ, so sánh lý thuyết với thực nghiệm, từ đó chọn thuật toán phù hợp.

**EN:** National high-school exam results contain about 1 million records per year. Score lookup and admission systems must sort, filter and search quickly. We build a **hand-written C++** sorting/searching library and a **Python** toolkit that generates data, benchmarks, plots, and compares theory with measurements, to decide which algorithm fits which situation.

---

## 2. Team / Thành viên

> Fill in the blanks. / Điền thông tin còn trống.

| Role / Vai trò | Full name / Họ tên | Student ID / MSSV | GitHub | Main area / Phần chính |
|---|---|---|---|---|
| **A** (Group leader / Nhóm trưởng) | ........ | ........ | `` | Infrastructure, hash table, radix sort, admission queries, data generation, UI |
| **B** | ........ | ........ | `........` | Basic sorts, searches, animation, search benchmarks |
| **C** | ........ | ........ | `........` | Quick sort, merge sort, multi-key sort, sort benchmarks, Introsort |

Group name / Tên nhóm: `Group.....` &nbsp;&nbsp; Repo: https://github.com/dhhthine/project-dsa

---

## 3. Scope / Phạm vi công việc

### C++ core (everything hand-written / tự viết toàn bộ)

- **Sorting / Sắp xếp (6):** Selection, Insertion, Bubble, Quick (3 pivot strategies / 3 cách chọn pivot: first-last, median-of-three, random), Merge, Radix.
- **Stable multi-key sort / Sắp xếp ổn định nhiều khóa:** admission score ↓, then math ↓, then ID ↑.
- **Searching / Tìm kiếm (3):** Linear, Binary, Interpolation.
- **Hash table / Bảng băm:** lookup by candidate ID (sbd), with resizing.
- **Admission queries / Truy vấn xét tuyển:** filter by subject group (A00, A01, B00, C00, D01…), combined score = 3 subjects + priority points, ranking, cut-off score for a quota (ties handled).
- **Counters / Bộ đếm:** number of comparisons and swaps, compared with theoretical formulas.
- **CLI:** reads CSV, writes result files, `--benchmark` mode.
- **Tests:** at least 10 automated tests including edge cases / ít nhất 10 test tự động, có edge case.

### Python

- `data_gen.py` – simulated exam data, ≥ 10⁶ records / sinh dữ liệu mô phỏng ≥ 10⁶ bản ghi.
- `baseline.py` – core algorithms re-implemented in pure Python / cài lại thuật toán lõi bằng Python thuần.
- `benchmark.py`, `benchmark_search.py` – timing + charts / đo thời gian + biểu đồ.
- `animate.py` – step-by-step sorting animation / animation từng bước.
- `app.py` – lookup / filter / cut-off interface (Streamlit or Tkinter) / giao diện tra cứu.

### Extensions (bonus) / Mở rộng (điểm cộng)

- **Introsort** (owner C), **pybind11** wrapper (owner A). Optional / tùy chọn: Timsort, external merge sort.

---

## 4. Project structure / Cấu trúc thư mục

```
project-dsa/
├── README.md
├── .gitignore
├── cpp/
│   ├── include/        # *.h  : record.h, counters.h, sorts_basic.h, sorts_fast.h,
│   │                   #        radix.h, searches.h, hash_table.h, admission.h
│   ├── src/            # *.cpp + main.cpp
│   ├── tests/          # test_*.cpp
│   └── CMakeLists.txt
├── python/
│   ├── requirements.txt
│   ├── data_gen.py
│   ├── baseline.py
│   ├── benchmark.py
│   ├── benchmark_search.py
│   ├── animate.py
│   └── app.py
├── data/               # small samples only (e.g. sample_1000.csv); large data is generated, NOT committed
├── results/            # measurements, charts
└── docs/               # DATA_FORMAT.md, proposal, report, slides
```

**VI:** Dữ liệu lớn (10⁶ dòng) **không commit** lên Git; chỉ commit script sinh dữ liệu có `seed` cố định để ai cũng tái tạo được.
**EN:** Large datasets (10⁶ rows) are **not committed**; only the generator script with a fixed `seed`, so anyone can reproduce them.

---

## 5. Data format / Định dạng dữ liệu

CSV with header (final spec in `docs/DATA_FORMAT.md`, written by A):

```
sbd,name,province,toan,van,ngoai_ngu,ly,hoa,sinh,su,dia,gdcd,priority_pts
01000001,Nguyen Van A,01,8.25,7.0,9.2,7.5,8.0,,,,,0.25
```

- **VI:** Ô trống = thí sinh không thi môn đó. Điểm theo thang 10.
- **EN:** An empty cell = the candidate did not take that subject. Scores are on a 10-point scale.

---

## 6. Timeline / Lịch trình

| Period / Giai đoạn | Work / Công việc | Milestone / Mốc |
|---|---|---|
| **Week 1** · 14–20/12/2026 | VI: Chốt nhóm, chọn đề tài, tạo repo, dựng khung, thống nhất định dạng CSV và CLI.<br>EN: Form group, pick topic, create repo, skeleton, agree on CSV format and CLI. | **20/12 – Register group & topic** (form in Appendix D) |
| **Week 2** · 21–27/12 | VI: Viết proposal; A xong `Record`/CSV/CLI; B, C bắt đầu thuật toán; sinh dữ liệu mẫu.<br>EN: Write proposal; A finishes `Record`/CSV/CLI; B, C start algorithms; generate sample data. | **27/12 – Submit proposal** |
| **Week 3** · 28/12–03/01/2027 | VI: Hoàn thiện C++ core, viết test, đối chiếu với `std::sort`; bắt đầu phần Python.<br>EN: Finish C++ core, write tests, verify against `std::sort`; start the Python part. | **Progress check – working C++ core demo (0.5 pts)**. Exact date: *to be announced by the lecturer / chờ giảng viên thông báo* |
| **Week 4** · 04–10/01 | VI: Benchmark 4 loại dữ liệu, biểu đồ, animation, giao diện, tích hợp, phần mở rộng.<br>EN: Benchmark 4 data types, charts, animation, UI, integration, extensions. | **10/01 – internal code freeze** |
| **Week 5** · 11–14/01 | VI: Viết báo cáo, slide, quay video, tập vấn đáp chéo.<br>EN: Write report, slides, record video, cross-rehearse the oral exam. | **14/01 – internal submission (safe margin)** |
| **Defense / Bảo vệ** · 15–20/01 | VI: 20 phút/nhóm: 10 phút thuyết trình + demo, 10 phút vấn đáp cá nhân.<br>EN: 20 min per group: 10 min presentation + demo, 10 min individual oral questions. | Defense |
| **Official deadline** | 23:59, **24/01/2027** – all deliverables. Late: −1 point/day, not accepted after 3 days. | |

> **Note / Lưu ý:** the assignment lists the defense week (15–20/01) *before* the submission deadline (24/01). Confirm with the lecturer; until then we aim to be ready by 14/01. / Đề ghi tuần bảo vệ trước hạn nộp; cần hỏi lại giảng viên, trong lúc chờ nhóm cố gắng xong trước 14/01.

---

## 7. Task allocation overview / Tổng quan phân công

> Every member writes code in **both** C++ and Python. Commit history is used to assess contributions.
> Mọi thành viên đều phải code **cả** C++ lẫn Python. Lịch sử commit dùng để đánh giá đóng góp.

| | A (leader) | B | C |
|---|---|---|---|
| **C++** | Skeleton, `Record`, CSV I/O, CLI, hash table, Radix sort, admission queries | Selection / Insertion / Bubble + counters, Linear / Binary / Interpolation search | Quick sort (3 pivots), Merge sort, stable multi-key sort, C++ benchmark mode, Introsort |
| **Python** | `data_gen.py`, `app.py`, pybind11 | `baseline.py` (insertion, bubble, binary), `animate.py`, `benchmark_search.py` | `baseline.py` (merge, quick), `benchmark.py` + charts |
| **Tests** | ≥ 3 | ≥ 3 | ≥ 3 |
| **Report** | Ch. 1, 3, 6 + appendices | Ch. 2, Ch. 5 (search part) | Ch. 4, Ch. 5 (sort part) |
| **Shared** | Slides (each own section), demo video (A), oral rehearsal (all), AI-usage declaration | | |

All tasks are tracked as **GitHub Issues** (filter by label `member-A`, `member-B`, `member-C`) and on the project board **DSA Topic 10**.
Tất cả công việc nằm ở **Issues** (lọc theo label `member-A/B/C`) và bảng project **DSA Topic 10**.

---

## 8. Guide for each member / Hướng dẫn cho từng người

### 8.1 Member A – Leader / Nhóm trưởng (infrastructure + data + UI)

1. **Week 1 – Skeleton / Dựng khung.** Create folders, `.gitignore`, `cpp/CMakeLists.txt`, `python/requirements.txt`, push to `main`. Register the group and topic before 20/12.
   *Tạo thư mục, `.gitignore`, `CMakeLists.txt`, `requirements.txt`; đăng ký nhóm và đề tài trước 20/12.*
2. **`Record` + CSV I/O + `docs/DATA_FORMAT.md`** (target 22/12). Push early; B and C depend on it. Handle empty scores and malformed lines.
   *Đẩy sớm vì B, C phụ thuộc; xử lý ô trống và dòng lỗi.*
3. **CLI `main.cpp`** (target 24/12): `--algo`, `--input`, `--output`, `--benchmark`; make it easy for B and C to register their algorithms.
   *Làm cho B, C dễ gắn thuật toán vào.*
4. **Proposal** (due 27/12): draft by 25/12, B and C review by 26/12, submit.
5. **`data_gen.py`:** truncated-normal scores per subject, 0.25 steps, blanks for subjects not taken, fixed seed; commit only `data/sample_1000.csv`.
6. **Hash table, Radix sort, admission queries, tests** (before the progress check). Radix: scale scores ×100 to integers. Cut-off: decide and document how ties are handled; test quota > number of candidates.
7. **Later / Sau đó:** `app.py` (Streamlit/Tkinter), pybind11 wrapper (bonus), report Ch. 1, 3, 6 + appendices (task allocation, AI-usage declaration), demo video, oral rehearsal.
8. **Leader duties / Việc của nhóm trưởng:** contact person with the lecturer, invite the lecturer to the repo, keep milestones and board updated, remind everyone to submit the peer-assessment form (Appendix C) individually.

### 8.2 Member B – Basic sorts, searches, animation

1. **Setup:** clone the repo, create a branch `feature/b-...`. Until A pushes `Record`, develop against `std::vector<int>` in isolation, then adapt.
   *Trong lúc chờ A đẩy `Record`, code thử trên `std::vector<int>`.*
2. **`counters.h`** (week 1, tell C): a small shared struct counting comparisons and swaps.
   *Struct dùng chung đếm số phép so sánh/hoán đổi; báo C biết để dùng chung.*
3. **`sorts_basic.h/.cpp`:** Selection, Insertion, Bubble. Bubble with an early-exit flag. Add best / average / worst complexity comments.
4. **`searches.h/.cpp`:** Linear, Binary, Interpolation (watch the division by zero when `a[hi] == a[lo]`). Prepare a **skewed-ID dataset** to show interpolation's worst case.
5. **Tests** (≥ 3): empty array, one element, duplicates, not found.
6. **Python:** `baseline.py` (insertion, bubble, binary search – no `sorted()`, no `bisect`), `animate.py` (≥ 4 algorithms, export GIF/MP4 for the slides), `benchmark_search.py` (linear vs binary vs interpolation, hash-table chain length and load factor).
7. **Report:** Ch. 2 (theory), Ch. 5 search part; your slide section; explain any anomaly in your charts (the oral exam asks for it).

### 8.3 Member C – Fast sorts, multi-key sort, sort benchmarks

1. **Setup:** clone the repo, create a branch `feature/c-...`; use `counters.h` from B.
2. **`sorts_fast.h/.cpp` – Quick sort** with 3 pivot strategies (first/last, median-of-three, random), selectable at runtime. Avoid stack overflow on sorted input (recurse on the smaller side / loop on the larger), or document the limit.
3. **Merge sort + stable multi-key comparator** (score ↓, math ↓, ID ↑). Include a **stability test**.
4. **C++ benchmark mode:** `--benchmark` runs an algorithm N times and writes `algo,n,run,time_ms,comparisons,swaps` to CSV for Python. Document the columns in `docs/DATA_FORMAT.md`.
5. **Tests** (≥ 3): sorted, reversed, all equal, many duplicates.
6. **Python:** `baseline.py` (merge, quick – coordinate with B by function to avoid merge conflicts) and `benchmark.py`: 4 distributions (random, nearly sorted, reversed, many duplicates), ≥ 5 runs per point with mean ± std, log-log charts with fitted slopes, hand-written C++ vs `std::sort` vs Python `sorted()`, measured counts vs theoretical formulas. O(n²) sorts only up to ~10⁵ (state the threshold in the report).
7. **Extension:** Introsort (quick sort with depth limit → heap sort / insertion sort).
8. **Report:** Ch. 4 (complexity analysis: loops, recurrences, Master theorem, best/average/worst), Ch. 5 sort part; your slide section.

**Theory cheat-sheet / Công thức tham khảo:** Selection n(n−1)/2 comparisons; Insertion & Bubble ≈ n²/4 average swaps/shifts; Merge T(n)=2T(n/2)+Θ(n) → Θ(n log n); Quick ≈ 1.39 n log₂ n average, Θ(n²) worst; Radix O(d·(n+k)); hash table expected O(1+α); interpolation O(log log n) average (uniform), O(n) worst.

---

## 9. Git workflow / Quy trình Git

**VI:** Không push thẳng lên `main`. Mỗi việc làm trên một nhánh riêng, mở Pull Request, có ít nhất 1 người khác xem lại rồi mới merge. **Commit nhỏ và đều mỗi ngày**; dồn commit vào tuần cuối sẽ bị trừ điểm.
**EN:** Do not push directly to `main`. Work on a branch per task, open a Pull Request, get at least one review, then merge. **Commit small and often**; cramming commits into the last week is penalized.

```powershell
# first time / lần đầu
git clone https://github.com/dhhthine/project-dsa.git
cd project-dsa

# start a task / bắt đầu một việc
git checkout main
git pull
git checkout -b feature/b-basic-sorts

# work, then commit often / làm và commit thường xuyên
git add .
git commit -m "feat: add selection sort with counters"
git push -u origin feature/b-basic-sorts

# open a pull request / mở PR
gh pr create --fill
```

- **Branch names / Tên nhánh:** `feature/<a|b|c>-<task>`, e.g. `feature/c-quicksort`.
- **Commit prefixes:** `feat:`, `fix:`, `test:`, `docs:`, `chore:`.
- **PR:** mention the issue, e.g. `Closes #12`. Reviewer checks: builds with `g++ -std=c++17 -O2 -Wall`, tests pass, complexity comments present.
- **Before pushing / Trước khi push:** `git pull` to get the latest `main`; resolve conflicts locally.
- Everybody must commit **both** C++ and Python files under their own name.

---

## 10. Coding rules / Quy tắc code

1. **Hand-written core only.** STL is allowed for `vector`, `string`, I/O and as a **baseline/verification** (`std::sort`, `std::unordered_map`…), never in place of the required core.
   *Chỉ được dùng STL cho vector/string/I/O và làm baseline; không dùng thay phần lõi bắt buộc.*
2. **Complexity comment on top of every hand-written function:**
   ```cpp
   // Time: O(n^2) average/worst, O(n) best | Space: O(1)
   void insertionSort(Record* a, int n, Counters& c);
   ```
3. Build must pass: `g++ -std=c++17 -O2 -Wall` (no errors; fix warnings). Python 3.10+, no absolute paths, dependencies in `requirements.txt`.
4. **Experiments:** large enough data (≥ 10⁵ for polynomial algorithms; for O(n²) state the n threshold), every measurement run **≥ 5 times**, report mean and standard deviation, record the machine configuration.
5. **AI tools** (ChatGPT, Claude, Copilot…) may be used for lookup, explanation, debugging, but must be **declared in the report appendix**. **Every line of code must be understood and explainable by its owner** at the oral exam – this decides the individual grade.
   *Mỗi dòng code phải được chủ sở hữu giải thích được khi vấn đáp.*
6. Code taken from the Internet must be cited. **Copying from another group or a previous cohort = 0 points for all groups involved.**

---

## 11. Build & run / Biên dịch và chạy

> Commands below are the plan; A keeps this section up to date as the code lands. / Phần này là dự kiến; A cập nhật khi có code.

```powershell
# C++
cd cpp
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\topic10.exe --list
.\build\topic10.exe --algo std --input ..\docs\example_input.csv --output ..\results\out.csv
.\build\topic10.exe --algo std --input ..\docs\example_input.csv --benchmark --runs 5

# Python
cd python
python -m venv .venv
.venv\Scripts\activate
pip install -r requirements.txt
python data_gen.py --n 1000000 --seed 42 --out ../data/exam_1m.csv
python benchmark.py
streamlit run app.py
## Tests / Chạy kiểm thử

One command from the project root (configure, build, run every test):
*Một lệnh ở thư mục gốc (cấu hình, build, chạy toàn bộ test):*

```powershell
powershell -ExecutionPolicy Bypass -File .\run_tests.ps1
```

Needs CMake, g++ (MinGW) in PATH. / *Cần có CMake và g++ (MinGW) trong PATH.*

| Test file (`cpp/tests/`) | Module |
|---|---|
| `test_csv_io.cpp` | CSV reader/writer |
| `test_hash_table.cpp` | Hash table |
| `test_radix.cpp` | Radix sort |
| `test_admission.cpp`, `test_order_admission.cpp`, `test_rank.cpp` | Admission queries, ranking, cut-off |
| `test_cli.cpp` | Command line and algorithm menu |

Edge cases covered include empty input, malformed lines, duplicate keys, ties at the cut-off and a quota larger than the number of candidates.
*Có kiểm tra ca biên: dữ liệu rỗng, dòng lỗi, khóa trùng, hòa điểm ở điểm chuẩn, chỉ tiêu lớn hơn số thí sinh.*
```

---

## 12. Deliverables checklist / Danh sách sản phẩm nộp

- [ ] **Registration form (Appendix D)** – by **20/12**
- [ ] **Proposal** (1–2 pages) – by **27/12**
- [ ] **Progress check:** working C++ core demo (0.5 pts)
- [ ] **Source code:** Git link + `GroupXX_SourceCode.zip`, with README
- [ ] **Report:** `GroupXX_Report.pdf`, 15–30 pages (excluding appendices), structure per Appendix B
- [ ] **Slides:** `GroupXX_Slides.pdf`, 10–15 slides
- [ ] **Demo video:** 3–5 minutes, unlisted YouTube / Google Drive link
- [ ] **Peer-assessment form (Appendix C):** each member submits **individually** (confidential)
- [ ] Lecturer invited to the private repository / mời giảng viên vào repo private

Report chapters (Appendix B): Cover · 1 Problem introduction · 2 Theoretical background · 3 Design and implementation · 4 Complexity analysis · 5 Experiments and evaluation · 6 Conclusion · References · Appendices (task allocation, AI-tool declaration, user guide).

---

## 13. Grading summary / Tóm tắt cách chấm

| Criterion / Tiêu chí | Points |
|---|---|
| A. C++ implementation (hand-written, correct, tests) | 3.0 |
| B. Python part (data, analysis, visualization/UI, integration) | 2.0 |
| C. Complexity analysis (theory + experiments agree/explained) | 1.5 |
| D. Real-world applicability | 1.0 |
| E. Report | 1.0 |
| F. Presentation & demo | 1.0 |
| G. Progress (proposal on time, core demo, regular commits) | 0.5 |
| **Total** | **10.0** (+ bonus up to 1.0, group grade capped at 10) |

**Individual grade = min(10; group grade × contribution factor) ± oral adjustment.**
Contribution factor 0.0–1.2 (default 1.0) from peer assessment, commit history and task table; oral adjustment −2.0 to +0.5.
*Mỗi thành viên bị hỏi riêng 2–3 câu về code của mình và của nhóm; không giải thích được code mang tên mình sẽ bị trừ điểm.*

---

## 14. Definition of Done / Tiêu chí hoàn thành một việc

- [ ] Code compiles with `g++ -std=c++17 -O2 -Wall` / Python runs from `requirements.txt`
- [ ] Complexity comment on every hand-written function
- [ ] Tests written and passing (include edge cases)
- [ ] Correct against `std::sort` / `sorted()` on sample data
- [ ] Pull Request reviewed by a teammate and linked to its Issue
- [ ] I can explain every line of my code (oral exam!)
