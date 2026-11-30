"""PDC Assignment 4 - Streamlit app: Q1 + Q2 (run the MPI C programs live) and Q3 (performance dashboard)."""
import json
import os
import shutil
import subprocess
import tempfile

import pandas as pd
import streamlit as st

st.set_page_config(page_title="PDC Assignment 5", layout="wide")

# ---------------------------------------------------------------- styling only
st.markdown(
    """
<style>
@import url('https://fonts.googleapis.com/css2?family=IBM+Plex+Sans:wght@400;500;600&family=IBM+Plex+Mono:wght@400;500&display=swap');

:root {
    color-scheme: light;
    --paper: #EDF1F5;
    --ink: #000000;
    --hover: #D90000;
    --navy: #16263F;
    --amber: #E3A008;
    --amber-soft: #FFE08A;
    --line: #9AA7B4;
    --card: #FFFFFF;
}

html, body, .stApp { font-family: 'IBM Plex Sans', sans-serif; color-scheme: light; }
.stApp { background: var(--paper); }
.block-container { padding-top: 1.6rem; max-width: 1280px; }
header[data-testid="stHeader"] { background: transparent; }

/* ALL text black */
[data-testid="stAppViewContainer"] *,
div[data-baseweb="popover"] *,
ul[role="listbox"] * {
    color: #000000 !important;
}

/* text turns red on hover */
[data-testid="stAppViewContainer"] :is(p, span, label, h1, h2, h3, h4, li, a, summary, button, small):hover,
[data-testid="stAppViewContainer"] :is(p, span, label, h1, h2, h3, h4, li, a, summary, button, small):hover *,
div[data-baseweb="popover"] li:hover,
div[data-baseweb="popover"] li:hover * {
    color: var(--hover) !important;
}

/* page banner */
.banner {
    background: var(--card);
    padding: 1.4rem 2rem;
    border: 1px solid var(--line);
    border-left: 8px solid var(--amber);
    border-radius: 6px;
    margin-bottom: 1.4rem;
}
.banner h1 {
    font-family: 'IBM Plex Sans', sans-serif;
    font-weight: 600;
    font-size: 1.9rem;
    letter-spacing: -0.01em;
    margin: 0;
    padding: 0;
}

/* section headings */
h2, h3 { font-family: 'IBM Plex Sans', sans-serif; font-weight: 600; letter-spacing: -0.01em; }
h2 { border-bottom: 2px solid #000; padding-bottom: 0.35rem; margin-bottom: 1rem; }

/* tabs as a segmented bar */
div[data-baseweb="tab-list"] {
    gap: 0;
    background: var(--card);
    border: 1px solid var(--line);
    border-radius: 6px;
    padding: 4px;
    width: fit-content;
}
button[data-baseweb="tab"] { height: 2.4rem; padding: 0 1.2rem; border-radius: 4px; font-weight: 500; }
button[data-baseweb="tab"][aria-selected="true"] { background: var(--amber-soft); font-weight: 600; }
div[data-baseweb="tab-highlight"], div[data-baseweb="tab-border"] { display: none; }

/* each program sits on its own card */
div[data-testid="stVerticalBlockBorderWrapper"] {
    background: var(--card);
    border: 1px solid var(--line);
    border-radius: 6px;
    box-shadow: none;
}

/* buttons */
.stButton > button {
    background: var(--amber-soft);
    border: 1.5px solid #000;
    border-radius: 4px;
    padding: 0.5rem 1.3rem;
    font-weight: 600;
}
.stButton > button:hover { background: #FFF1C2; border-color: var(--hover); }
.stButton > button:focus-visible { outline: 3px solid var(--navy); outline-offset: 2px; }

/* code and output */
div[data-testid="stCode"], div[data-testid="stCode"] pre, div[data-testid="stCode"] code, pre, code {
    background: #F4F6F8 !important;
    font-family: 'IBM Plex Mono', monospace !important;
    font-size: 0.86rem;
}
div[data-testid="stCode"] { border: 1px solid var(--line); border-radius: 4px; }

/* expander, inputs, tables */
div[data-testid="stExpander"] { border: 1px solid var(--line); border-radius: 4px; background: #F7F9FB; }
div[data-baseweb="select"] > div, div[data-testid="stNumberInput"] input {
    background: #FFFFFF !important;
    border-radius: 4px;
    border-color: var(--line);
}
div[data-testid="stDataFrame"] { border: 1px solid var(--line); border-radius: 4px; }
/* dropdown list stays light, even in dark mode */
div[data-baseweb="popover"],
div[data-baseweb="popover"] > div,
div[data-baseweb="popover"] ul,
div[data-baseweb="menu"],
ul[role="listbox"] {
    background: #FFFFFF !important;
    color-scheme: light;
}
div[data-baseweb="popover"] li,
ul[role="listbox"] li,
ul[role="listbox"] [role="option"] {
    background: #FFFFFF !important;
}
div[data-baseweb="popover"] li:hover,
ul[role="listbox"] li:hover,
ul[role="listbox"] [role="option"]:hover,
ul[role="listbox"] [aria-selected="true"] {
    background: var(--amber-soft) !important;
}
div[data-baseweb="select"] svg { fill: #000000 !important; }
.out-label { font-size: 0.9rem; font-weight: 600; margin-bottom: 0.3rem; }
</style>
""",
    unsafe_allow_html=True,
)

# key: (c file, title, what it does, allowed process counts, default p, needs a/b range, sort output lines?)
PROGRAMS = {
    "1A": ("1A_message_chain.c", "1A - Point-to-point message chain",
           "P0 sends 42 -> P1 doubles it -> P2 adds 10 -> P3 prints the final value (needs exactly 4 processes).", [4], 4, False, False),
    "1B1": ("1B_ring_blocking.c", "1B (version 1) - Ring with blocking Send/Recv",
            "Each process sends its rank to the next one in the ring. Even ranks send first, odd ranks receive first.", [2, 3, 4, 5, 6, 8], 4, False, True),
    "1B2": ("1B_ring_nonblocking.c", "1B (version 2) - Ring with non-blocking Isend/Irecv",
            "Same ring using MPI_Isend / MPI_Irecv / MPI_Waitall. Output matches version 1.", [2, 3, 4, 5, 6, 8], 4, False, True),
    "1C": ("1C_all_to_all.c", "1C - All-to-all exchange with Send/Recv only",
           "Every process sends one value to every other process; the program verifies recv_buf[i] == i*10 + rank.", [2, 3, 4, 5, 6], 3, False, True),
    "2A": ("2A_array_sum.c", "2A - Parallel array sum (Scatter + Reduce)",
           "Sums 1..1,000,000 across processes, checks N(N+1)/2 and prints the elapsed time.", [1, 2, 4, 5, 8], 4, False, False),
    "2B": ("2B_prime_counter.c", "2B - Prime counter (Bcast + Gather)",
           "Counts primes in [a, b] by splitting the range over the processes.", [1, 2, 3, 4, 6, 8], 4, True, False),
    "2C": ("2C_matrix_vector.c", "2C - Matrix-vector multiplication (Bcast + Scatter + Gather)",
           "8x8 matrix A[i][j] = i + j times x[i] = i + 1, checked against a serial result.", [1, 2, 4, 8], 4, False, False),
}
SAMPLES = json.load(open("sample_outputs.json")) if os.path.exists("sample_outputs.json") else {}


@st.cache_resource
def compile_program(c_file):
    """Compile a C file once with mpicc and return the path of the executable."""
    out_dir = tempfile.mkdtemp()
    exe = os.path.join(out_dir, c_file.replace(".c", ""))
    res = subprocess.run(["mpicc", "-O2", "-o", exe, os.path.join("mpi_programs", c_file)],
                         capture_output=True, text=True)
    return (exe, "") if res.returncode == 0 else (None, res.stderr)


def run_mpi(c_file, p, args, sort_lines):
    exe, err = compile_program(c_file)
    if exe is None:
        return "Compile error:\n" + err
    cmd = ["mpirun", "-np", str(p), "--oversubscribe"]
    if hasattr(os, "geteuid") and os.geteuid() == 0:
        cmd.append("--allow-run-as-root")
    env = dict(os.environ, OMPI_MCA_btl_vader_single_copy_mechanism="none")
    try:
        res = subprocess.run(cmd + [exe] + args, capture_output=True, text=True, timeout=30, env=env)
    except subprocess.TimeoutExpired:
        return "Timed out after 30 s"
    text = res.stdout
    if sort_lines:                                    # processes print in random order, so sort for readability
        text = "\n".join(sorted(text.strip().splitlines())) + "\n"
    return text + (res.stderr if res.returncode != 0 else "")


def show_program(key):
    c_file, title, desc, p_options, p_default, needs_range, sort_lines = PROGRAMS[key]
    with st.container(border=True):
        st.subheader(title)
        left, right = st.columns([1, 1.25], gap="large")

        # left: description + controls
        with left:
            st.write(desc)
            p = st.selectbox("Number of processes (p)", p_options, index=p_options.index(p_default), key=f"p_{key}")
            args = []
            if needs_range:
                c1, c2 = st.columns(2)
                a = c1.number_input("a (start)", 0, 2_000_000, 2, key=f"a_{key}")
                b = c2.number_input("b (end)", 1, 2_000_000, 100_000, key=f"b_{key}")
                args = [str(int(a)), str(int(b))]
            run = st.button("Compile & run", key=f"run_{key}")

        # right: output
        with right:
            st.markdown('<div class="out-label">Output</div>', unsafe_allow_html=True)
            if run:
                if shutil.which("mpicc") and shutil.which("mpirun"):
                    with st.spinner("Running..."):
                        st.code(run_mpi(c_file, p, args, sort_lines), language="text")
                else:
                    st.info("MPI is not installed on this server, so here is a recorded sample run instead.")
                    st.code(SAMPLES.get(key, "No sample available."), language="text")
            else:
                st.caption("Press Compile & run to see the result here.")

        with st.expander("Show C source code"):
            st.code(open(os.path.join("mpi_programs", c_file)).read(), language="c")


def show_q3():
    st.header("Q3 - Parallel Performance Analyzer (Monte-Carlo pi)")
    if not os.path.exists("results/metrics.csv"):
        st.warning("Copy the `results/` and `figures/` folders produced by main.ipynb next to this app.")
        return
    df = pd.read_csv("results/metrics.csv")
    with st.container(border=True):
        st.dataframe(df, width="stretch")

    chart_col, size_col = st.columns([2, 1], gap="large")
    with chart_col:
        with st.container(border=True):
            metric = st.selectbox("Metric to plot", ["S", "E", "T_P", "C", "T_o", "f"], index=0)
            chart = df.pivot(index="p", columns="n", values=metric)
            chart.columns = [f"n = {n:.0e}" for n in chart.columns]
            st.line_chart(chart)
    with size_col:
        with st.container(border=True):
            st.subheader("Problem size needed for E >= 0.6")
            for p in sorted(df[df.p > 1].p.unique()):
                ok = df[(df.p == p) & (df.E >= 0.6)]
                st.write(f"p = {p}: " + (f"n = {int(ok.n.min()):.0e}" if len(ok) else "not reached for any tested n"))

    st.subheader("Figures")
    names = [n for n in ["dashboard", "time_vs_p", "speedup_vs_p", "efficiency_vs_p", "overhead_vs_p"]
             if os.path.exists(f"figures/{n}.png")]
    if "dashboard" in names:
        st.image("figures/dashboard.png", width="stretch")
        names.remove("dashboard")
    for i in range(0, len(names), 2):
        cols = st.columns(2, gap="large")
        for col, name in zip(cols, names[i:i + 2]):
            col.image(f"figures/{name}.png", width="stretch")


st.markdown('<div class="banner"><h1>PDC Assignment 4 - Message-Passing Paradigm</h1></div>',
            unsafe_allow_html=True)
tab1, tab2, tab3 = st.tabs(["Q1 - Ring & Deadlock", "Q2 - Collectives", "Q3 - Performance Analyzer"])
with tab1:
    st.header("Q1 - Ring Communication & Deadlock-Safe MPI")
    for k in ["1A", "1B1", "1B2", "1C"]:
        show_program(k)
with tab2:
    st.header("Q2 - MPI Collective Operations")
    for k in ["2A", "2B", "2C"]:
        show_program(k)
with tab3:
    show_q3()
