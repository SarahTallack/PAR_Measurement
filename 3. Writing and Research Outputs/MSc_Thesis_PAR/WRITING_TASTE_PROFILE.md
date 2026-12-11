# Writing Taste Profile — Sarah Tallack (TLLSAR002)

## Context
- Author: Sarah Tallack (Sarah Janet Cragoe Tallack), student number TLLSAR002, UCT Department of Electrical Engineering.
- Current project: MSc (Eng) thesis, "Photosynthetically Active Radiation (PAR) Measurement", supervised by R.A. Verrinder, HOD Prof. M.A. Khan. Ethics STU-EBE-2025-PSQ001495. ORCID 0000-0002-1725-8353.
- Prior work sampled: EEE4022S final-year project report (BSc Mechatronics) on PAR; EEE2048F communication report; CSC1016S SIPP essay; CML4607F assignment; CON2026S project-management assignments; lab reports (EEE1006F/1007S/2045F/2046F/2047S/3092F, PHY2010S).
- Writing workspace: `G:\My Drive\1. Masters\PAR_Measurement\3. Writing and Research Outputs\MSc_Thesis_PAR` (LaTeX, pdfLaTeX, subfiles, natbib author-year, glossaries/acronyms).

## Observed writing style
- Formal academic register; third person in body text ("The aim of this project is...", "The results showed...", "It was found that...").
- First person only in acknowledgements and where appropriate ("I would like to thank...").
- Structured, hierarchical sections: Background, Problem statement, Objectives, Scope/Limitations/Assumptions, Plan of development; requirements stated as numbered "shall" lists.
- Abstracts: self-contained, answering what/how/conclusions; no abbreviations, no telegraphic phrases. No hard word limit (UCT guidance suggests ~350 words); aim for concise.
- Citations: author-year via natbib \citep{}/\cite{}; references in .bib. (MSc default: confirmed.)
- Acronyms introduced with \acrshort{}/\gls{}; figure/table captions `Figure C.N: Sentence.` / `Table C.N: Sentence.` with inline attribution.
- Tables for data/parameter/result content only (not requirements); caption `Table C.N: Sentence.` above the table with inline attribution ("taken from [x]"), no "Source:" lines.
- Clear, precise technical vocabulary; passive voice common for methods.
- Conclusions summarise findings; recommendations as separate chapter.
- Reports follow: Title page, Declaration, Abstract, Acknowledgements, ToC, LoF, LoT, Glossary, chapters, Bibliography, Appendices.
- Lab/practical reports: aim, method, results, discussion, conclusion.
- Essays: introduction, body, conclusions/recommendations, references.
- Acknowledgements warm and personal, naming individuals with specific contributions.
- Word-count tracking noted (e.g., "Word Count of Content Pages: 9987").
- British English spelling (babel british).

## Inferred preferences (taste)
- Formal academic tone unless asked otherwise.
- Third-person body text; first person only in acknowledgements/reflections.
- Structured outlines with numbered sections; requirements as numbered "shall" lists.
- Author-year (natbib \citep) citations; British English.
- LaTeX subfile-per-chapter structure.
- Concise, precise sentences; avoid filler.
- Explicit scope/limitations/assumptions sections.
- Recommendations as separate chapter/section.
- Figures/tables with `Figure C.N: Sentence.` / `Table C.N: Sentence.` captions and inline source citations.

## Confirmed preferences (interview, 2026-10-23)
- Length: hard ceiling of 50 000 words excluding appendices and references; track content word counts as writing proceeds.
- Detail balance: balanced depth between design/methods chapters and results/discussion; interpretation concentrated in the discussion.
- House style: UCT EEE thesis guide is primary; the two theses in `3. Writing and Research Outputs/Old MSc Theses` (Naveed 2022, Bright 2024) are the authoritative style model where the guide is silent (2026-12-08 — supersedes the UG PAR report/REF-01 conventions, which Sarah has rejected). Document structure must not be changed without explicit permission.
- Delivery: draft new sections for review, then integrate into subfiles on approval; small fixes edited directly in the .tex files.
- Figures/tables: placed inline near their first reference; existing `figs/` file names and folders preserved.
- Labels: prefixed labels (`sec:`, `fig:`, `tab:`, `eq:`, `acr:`) with a `\todo`-style marker for open items.
- Units/terms: interleaved SI units (siunitx where available); PAR photon flux as µmol m⁻² s⁻¹; full sensor names on first use with `\acrshort{}`.
- Citations: author-year `\citep{}`/`\cite{}` on every factual claim; hedge claims not directly supported by evidence.
