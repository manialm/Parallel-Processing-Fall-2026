// --- Document Configuration ---
#let unit_title = "Parallel Computing"
#let assignment_title = "HW1"
#let author_name = "Mani Alimadadi"
#let student_number = "40532345"

#let accent_color = rgb("#2b547e") 

// --- Page & Typography Setup ---
#set page(
  paper: "a4",
  margin: (top: 2.5cm, bottom: 2.5cm, left: 2.2cm, right: 2.2cm),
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
  font: ("Inter", "Helvetica Neue", "Arial", "Liberation Sans"),
  size: 11pt,
  fill: luma(30),
  lang: "en"
)

#set par(
  justify: true,
  leading: 0.65em,
)

// --- Custom Helper Components ---

// Clean styled box for Questions
#let question(number, title: none, body) = {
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
        Question #number #if title != none [: #title]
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

#question(1, title: "Algorithmic Complexity")[
  Explain the difference between $O(n log n)$ and $O(n^2)$ time complexity. Provide a brief example of a sorting algorithm for each.
]

#answer[
  Replace this placeholder text with your response to Question 1. 
  
  You can include inline math like $T(n) = 2T(n/2) + O(n)$, display equations:

  $sum_(i=1)^n i = (n(n+1)) / 2$

  or bulleted lists:
  - *Merge Sort:* Operates in $O(n log n)$ time across all cases.
  - *Bubble Sort:* Operates in $O(n^2)$ time in the average and worst cases.
]

#question(2, title: "Code Implementation")[
  Write a short recursive function in Python to compute the $n$-th Fibonacci number.
]

#answer[
  Here is the implementation placeholder:

  ```python
  def fibonacci(n: int) -> int:
      if n <= 1:
          return n
      return fibonacci(n - 1) + fibonacci(n - 2)
      ```
]

#question(3)[
Placeholder for a question without an optional subtitle. Simply delete or duplicate these #question and #answer blocks as needed for your assignment.
]

#answer[
Your final answer goes here.
]