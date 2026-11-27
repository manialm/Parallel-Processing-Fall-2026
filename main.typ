// --- Document Configuration ---
#let unit_title = "Parallel Computing"
#let assignment_title = "HW1"
#let author_name = "Mani Alimadadi"
#let student_number = "40532345"

#let accent_color = rgb("#2b547e")

// --- Page & Typography Setup ---
#set page(
  paper: "a4",
  margin: (top: 2.5cm, bottom: 2.5cm, left: 1.8cm, right: 1.8cm),
  // Header and footer (hidden on the title page)
  header: context {
    if counter(page).get().first() > 1 [
      #set text(size: 9pt, fill: gray)
      #assignment_title
      #h(1fr)
      #author_name (#student_number)
      #v(-6pt)
      #line(length: 100%, stroke: 0.5pt + luma(200))
    ]
  },
  footer: context {
    if counter(page).get().first() > 1 [
      #set text(size: 9pt, fill: gray)
      #line(length: 100%, stroke: 0.5pt + luma(200))
      #v(-6pt)
      #h(1fr)
      Page #counter(page).display("1 of 1", both: true)
    ]
  },
)

#set text(
  font: ("Inter", "Liberation Sans"),
  size: 13pt,
  fill: luma(30),
  lang: "en",
)

#set par(
  justify: true,
  leading: 0.65em,
)

// --- Custom Helper Components ---

// Clean styled box for Questions
#let item(label, number, title: none, body) = {
  v(1.2em)
  block(
    width: 100%,
    fill: accent_color.lighten(94%),
    stroke: (left: 3.5pt + accent_color),
    inset: (x: 12pt, y: 10pt),
    radius: (right: 4pt),
    breakable: false,
    [
      #text(weight: "bold", fill: accent_color, size: 11.5pt)[
        #label #number #if title != none [: #title]
      ]
      #v(4pt)
      #body
    ],
  )
  v(0.6em)
}

// Styled label for Answers
#let answer(body) = {
  text(weight: "bold", fill: luma(80), size: 10pt)[SOLUTION:]
  v(4pt)
  body
  v(1em)
}

#let peterson_results(path) = {
  let rows = csv(path).slice(1)
  let cells = rows
    .map(row => (
      row.at(2),
      row.at(3),
      row.at(4),
      row.at(6),
      row.at(7),
      if row.at(11) == "correct" { "Yes" } else if row.at(11) == "timeout" { "Timeout" } else { "No" },
    ))
    .flatten()
  table(
    columns: 6,
    inset: 5pt,
    align: center,
    stroke: 0.4pt + luma(180),
    [*F*], [*Run*], [*Time (s)*], [*Speedup*], [*Karp-Flatt e*], [*Correct?*],
    ..cells,
  )
}

#let lock_results(path) = {
  let rows = csv(path).slice(1).filter(row => row.at(1) == "16" or row.at(1) == "32")
  let cells = rows
    .map(row => (
      row.at(2),
      row.at(1),
      row.at(3),
      row.at(4),
      row.at(6),
      row.at(7),
      if row.at(11) == "correct" { "Yes" } else if row.at(11) == "timeout" { "Timeout" } else { "No" },
    ))
    .flatten()
  table(
    columns: 7,
    inset: 4pt,
    align: center,
    stroke: 0.4pt + luma(180),
    [*F*], [*N*], [*Run*], [*Time (s)*], [*Speedup*], [*Karp-Flatt e*], [*Correct?*],
    ..cells,
  )
}

// --- Title Page ---
#page(header: none, footer: none)[
  #v(1fr)

  // Top accent bar
  #rect(width: 4cm, height: 4pt, fill: accent_color, radius: 2pt)
  #v(1em)

  #v(-0.4em)
  #text(size: 28pt, weight: "bold", fill: luma(20))[
    #unit_title
  ]

  #v(0.5em)
  #text(size: 16pt, fill: luma(90))[
    #assignment_title
  ]

  #v(2fr)

  // Author & Student Details Card
  #block(
    width: 100%,
    stroke: (top: 1pt + luma(200), bottom: 1pt + luma(200)),
    inset: (y: 16pt),
    [
      #grid(
        columns: (auto, 1fr),
        row-gutter: 10pt,
        column-gutter: 24pt,
        text(weight: "bold", fill: luma(100))[Author:], text(weight: "semibold")[#author_name],
        text(weight: "bold", fill: luma(100))[Student Number:], [#student_number],
      )
    ],
  )

  #v(0.5fr)
]

// --- Document Content / Placeholders ---

#item("Aside", 1, title: "Explain the formula for W")[
  The homework description states $W = T_C dot (1 − F) / (F dot a)$. Why?
]

#answer[
  The serial work is done in `shared_work`, is denoted by $C$, and the parallel work, which is many iterations of `private_work(1)` = $a$ is done, which is $W dot a$. So, the serial fraction $F = C / (W dot a) + C$. Therefore, we obtain

  $F dot (W dot a + C) &= C \
  F dot W dot a + F dot C &= C \
  F dot W dot a &= C (1 - F) \
  W &= C dot (1 - F) / (F dot a)$
]


#item("Task", "1a", "1a. Calibration table. For F = 0.5 and F = 0.1, show W, C and F_measured.")

#answer[
  I ran `make measure` to calibrate the work ratios.

  #table(
    columns: (1fr, 1fr, 1fr, 1fr, 1fr, 1fr, 1fr),
    inset: 8pt,
    align: center,
    stroke: 0.5pt + luma(180),
    [*F_target*], [*W*], [*C*], [*$a$ (ns)*], [*$t_W$ (ns)*], [*$t_C$ (ns)*], [*F_measured*],
    [0.50], [1], [64], [60.84], [60.85], [50.09], [0.4515],
    [0.10], [8], [64], [60.84], [449.42], [50.27], [0.1006],
  )
]

#item("Task", "1b", title: "No lock. Histogram race at N = 2, 4, and 16")[
]

#answer[
  I ran `make run N=2`, `make run N=4`, and `make run N=16` with no lock, $C = 64$, $W = 1$, and `TOTAL_ITERS = 100000`. The `volatile` declaration is needed so the compiler does not keep shared counter and bucket writes in registers or optimize away repeated memory accesses. We want to see the _memory_ race happen. Without synchronization, parallel increments such as `S.hist[x >> 58]++` and `S.total++` are read-modify-write operations that different threads can interleave, losing updates.

  #grid(
    columns: (1fr, 1fr),
    column-gutter: 10pt,
    [
      #table(
        columns: (auto, 1fr, 1fr, 1fr),
        inset: 3pt,
        align: center,
        stroke: 0.4pt + luma(180),
        [*i*], [*N=2*], [*N=4*], [*N=16*],
        [0], [98780], [97343], [76325],
        [1], [99070], [97790], [76610],
        [2], [98820], [97451], [76577],
        [3], [98116], [96849], [76041],
        [4], [98467], [97134], [74351],
        [5], [98275], [96884], [74179],
        [6], [98361], [96896], [74460],
        [7], [98249], [96852], [74284],
        [8], [98770], [97331], [74629],
        [9], [99175], [97666], [74747],
        [10], [98423], [97088], [74503],
        [11], [98764], [97388], [74427],
        [12], [98620], [97302], [74628],
        [13], [98847], [97575], [74502],
        [14], [98299], [96896], [74342],
        [15], [98641], [97318], [74657],
        [16], [97926], [96618], [74038],
        [17], [98681], [97342], [74425],
        [18], [98251], [96898], [74333],
        [19], [98725], [97345], [74684],
        [20], [98600], [97317], [74391],
        [21], [98688], [97339], [74429],
        [22], [98472], [97157], [74498],
        [23], [98107], [96844], [74160],
        [24], [98645], [97294], [74560],
        [25], [98604], [97269], [74480],
        [26], [98276], [96910], [74246],
        [27], [98145], [96810], [74075],
        [28], [98181], [96920], [74357],
        [29], [98201], [96746], [74313],
        [30], [98942], [97647], [74883],
        [31], [98530], [97194], [74516],
      )
    ],
    [
      #table(
        columns: (auto, 1fr, 1fr, 1fr),
        inset: 3pt,
        align: center,
        stroke: 0.4pt + luma(180),
        [*i*], [*N=2*], [*N=4*], [*N=16*],
        [32], [98404], [97125], [74594],
        [33], [98479], [97145], [74509],
        [34], [98593], [97272], [74487],
        [35], [98325], [97024], [74117],
        [36], [98981], [97474], [74635],
        [37], [98747], [97310], [74404],
        [38], [98866], [97435], [74871],
        [39], [98803], [97380], [74478],
        [40], [97988], [96581], [74334],
        [41], [98066], [96784], [74359],
        [42], [98691], [97167], [74671],
        [43], [98032], [96658], [74187],
        [44], [98154], [96816], [74104],
        [45], [98229], [96866], [74516],
        [46], [98339], [97012], [74397],
        [47], [98856], [97439], [74627],
        [48], [98427], [97081], [74431],
        [49], [98409], [96940], [74251],
        [50], [98745], [97298], [74599],
        [51], [99013], [97676], [74597],
        [52], [99243], [97858], [74918],
        [53], [98470], [97182], [74429],
        [54], [98585], [97267], [74408],
        [55], [98222], [96917], [74244],
        [56], [98829], [97591], [74748],
        [57], [98688], [97312], [74487],
        [58], [98971], [97672], [74544],
        [59], [98145], [96857], [74129],
        [60], [98345], [96822], [74812],
        [61], [98842], [97404], [75279],
        [62], [98203], [96614], [74799],
        [63], [98544], [97015], [75090],
      )
    ],
  )

  The expected total and histogram sum are both $100000$. I guessed, by increasing the number of threads, there would be more opportunity for race conditions to happen. I checked by measuring `S.total` values, which were $95974$ for $N=2$, $93989$ for $N=4$, and $71538$ for $N=16$, so the undercount did grow with $N$, confirming the prediction. The bucket values also differ from the serial result, confirming a correctness failure in addition to the lost shared counter updates.

  For a smaller critical section, $C = 16$, I repeated the runs:

  #table(
    columns: (1fr, 1fr),
    inset: 8pt,
    align: center,
    stroke: 0.5pt + luma(180),
    [*$N$*], [*Observed `S.total`*],
    [2], [99034],
    [4], [81259],
    [16], [51855],
  )

  I saw a larger drop in `S.total` when lowering C to 16. I think it is because shorter `shared_work` critical section make threads collide on `S.total` and `S.hist` more frequently.
]


#item("Task", "2", title: "Peterson's Lock (2 Threads)")[

  Implement Peterson's lock as in the lecture slides (occupied[2] and last). Protect S->total and stress-test it
]

#answer[
  The tables show the three runs for each target serial fraction. Correctness is checked against the serial result, including `S.total`, `max_score`, and every histogram bucket.

  *A. Plain*
  #peterson_results("csv/peterson_plain.csv")

  *B. Volatile*
  #peterson_results("csv/peterson_volatile.csv")

  *C. Fixed (C11 atomics)*
  #peterson_results("csv/peterson_fixed.csv")

  Plain and volatile were incorrect in all six runs; the fixed atomic variant was correct in all six runs. No runs timed out. Out of curiousity, I experimented with more relaxed ordering than sequential consistency for the atomics version, and it resulted in incorrect results.
]

#item("Task", "2", title: "What can go wrong")[
  1. What can the compiler do wrong with variant A?
  2. What can the CPU do wrong in variant B? (Hint: a store waits in a store buffer while a later load runs first, called StoreLoad reordering. Draw a timeline of two threads showing both entering the critical section.)
]

#answer[
  1. in variant A, a plain `int` is used, which has no protection against concurrency. During optimization the compiler might assume the variable is never changed in another thread, attempting to cache it in a register and not reading it from memory. But that will result in one thread reading a stale value for `occupied[other]` or `last`, being fooled that the lock is held by another thread and it will loop indefinitely.
  2. This happens rarely (because this variant performs better than plain int), but if the setting of `occupied[me]` is stored in the store buffer of each thread and not yet commited to memory, then both threads will read a stale value for `occupied` assuming it is unoccupied and thus entering the critical section at the same time.
]

#item("Task", "3 Tables", title: "The Lock Zoo")[
  Implementing five locks and comparing them with `pthread_mutex_t`
]

#answer[
  The lock-zoo sweep ran TAS, TTAS, TTAS with backoff, ticket, and pthread mutex with $N = 16$ and $N = 32$, at both target serial fractions. The tables summarize the three runs already stored in the corresponding CSV files.

  *TAS*
  #lock_results("csv/tas.csv")

  *TTAS*
  #lock_results("csv/ttas.csv")

  *TTAS with backoff*
  #lock_results("csv/ttas_backoff.csv")

  *Ticket*
  #lock_results("csv/ticket.csv")

  *pthread mutex*
  #lock_results("csv/pthread_mutex.csv")
]

#item(
  "Task",
  "3",
  title: "Memory orders",
)[Use acquire to take the lock and release to free it. In 2-3 sentences, explain why this is enough (no seq_cst needed). Spin-read loops may use relaxed.
]

#answer[
  When Thread A unlocks with `memory_order_release`, all of Thread A's writes inside the critical section (such as updates to `S->hist, S->total, and S->max_score`) become visible before the lock state is released. When Thread B later acquires that same lock with `memory_order_acquire`, it synchronizes with Thread A's release and sees all of those prior writes—which is all you need to protect the shared data inside a single lock's critical section without paying for full global seq_cst ordering across all threads and variables.
]
