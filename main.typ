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
  }
)

#set text(
  font: ("Inter", "Liberation Sans"),
  size: 13pt,
  fill: luma(30),
  lang: "en"
)

#set par(
  justify: true,
  leading: 0.65em,
)

// --- Custom Helper Components ---

// Clean styled box for Questions
#let task(number, title: none, body) = {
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
        Task #number #if title != none [: #title]
      ]
      #v(4pt)
      #body
    ]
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
    ]
  )
  
  #v(0.5fr)
]

// --- Document Content / Placeholders ---

#task("1a", "1a. Calibration table. For F = 0.5 and F = 0.1, show W, C and F_measured.")

#answer[
  We ran `make measure` to calibrate the work ratios.
  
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

#task(1, title: "Explain the formula for W")[
  The homework description states $W = T_C dot (1 − F) / (F dot a)$. Why?
]

#answer[
  The serial work is done in `shared_work`, is denoted by $C$, and the parallel work, which is many iterations of `private_work(1)` = $a$ is done, which is $W dot a$. So, the serial fraction $F = C / (W dot a) + C$. Therefore, we obtain

  $F dot (W dot a + C) &= C \
  F dot W dot a + F dot C &= C \
  F dot W dot a &= C (1 - F) \
  W &= C dot (1 - F) / (F dot a) $
]

#task(2, title: "Calculating `a`")[
  `private_work(1)`
]

#answer[
  Calculating `a = private_work(1)` resulted in the number 118ns.
]

#task(3)[
Placeholder for a question without an optional subtitle. Simply delete or duplicate these #task and #answer blocks as needed for your assignment.
]

#answer[
Your final answer goes here.
]
