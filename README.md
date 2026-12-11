# Fulmis assessment: an LLM serving engine

You will build the scheduler inside an LLM inference server, a simplified version of what vLLM does, in four levels.

The full brief is [Fulmis-Assessment-LLM-Serving.pdf](Fulmis-Assessment-LLM-Serving.pdf). Read it before you start writing code.

## Rules

- 90 minutes in one sitting. The clock starts when you open the brief.
- Any language, standard library only.
- No AI tools and no help from anyone. Your language's documentation is fine.
- Do the levels in order. They are worth 15, 20, 30 and 35 points, and each is graded on more tests than the examples here.

## Files

| File | What it is |
|---|---|
| `Fulmis-Assessment-LLM-Serving.pdf` | The brief |
| `examples/level1.in` to `level4.in` | Example inputs, one per level |
| `examples/level1.out` to `level4.out` | The expected output for each |
| `run_examples.py` | Checks your program against the four examples |
| `starter.cpp`, `starter.py` | Starting points that read the input and print one line per command |

## Testing

```bash
g++ -O2 -std=c++17 -o solution solution.cpp
python3 run_examples.py ./solution
```

or for Python:

```bash
python3 run_examples.py python3 solution.py
```

## When you finish

Hand in by pull request, when you are done or at 90 minutes:

1. Fork this repo.
2. Put your code in a folder named after your GitHub username, for example `vicente/solution.cpp`.
3. Open a pull request to this repo. In the description, write the time you started and the time you finished.

Your solution will be public.
