-- SPDX-License-Identifier: Apache-2.0
import LeanSlang
/-!
# The microKanren search, as a Slang kernel

The whole search of `vkr_runtime.cpp` (Hemann and Friedman's streams, delayed calls, Byrd's tabling, the goal
interpreter over the bytecode of `vkr.h`) written over int buffers, since Slang has no recursion and no heap.
Pointers become heap indices (0 is null); each recursive routine keeps an explicit stack.

Buffers (all int): `W` the program words, `H` the heap, `R` the registers, `S` the term stack (inst, unify,
key, copy), `C` the stream stack (whnf), `EV` the goal stack (eval), `K` the variant key, `KV` its variables,
`MP` copy_term's variable map, `OC` the occurs check's stack, `B` the bindings, `RS` reroot's stack, `CP` the
depth-first mode's choice points and `TR` its trail.

The substitution is a persistent array by Baker's rerooting: `B[var]` holds the bindings of one version, the
root, and every other version is a chain of diffs to it. A version node is `[kind, var, value, next]`: kind 1
the root (its array is `B`), kind 2 a diff (this version is `next` with `B[var] = value`). A lookup in the root
is one read; using another version first reroots to it, reversing the diffs on the way, so a search that moves
one level at a time pays one diff per move. `H[40]` is the empty version.

Depth-first mode (commands 6 and 7) runs a program with one relation and no tick, which has no delays: its
streams are then depth-first search, so it runs as one, with the same answers in the same order. A binding is
written to `B` and recorded on the trail; a choice point keeps the alternative, the goals after it, the trail
top, the heap top, the log and the variables. Backtracking undoes the trail and resets the heap top: the failed
branch allocated everything above the mark, so its memory is one arena, freed at once.

Heap objects, in words:
  term   [tag, id, lo, hi]          TV id; TI/TF the 64 bits lo, hi; TB/TS id; TP lo = first, hi = rest
  sub    [var, term, next]          varb [index, term, next]      log [fmt, n, terms, next]
  state  [sub, counter, vars, log]
  stream [kind, state, a, b, goal, frame, entry, index, susps, nsusp]   reuse: b the end of its answers, -1 unread
  entry  [rel, nparams, key, keylen, answers, keys, keylens, count, cap, next]     susp [entry, seen, stream]
Fixed: `H[8]` a scratch root, `H[16]` the empty list, `H[24]` the empty stream, `H[64..]` where a failed
allocation lands while the error unwinds.

Registers: 0 heap top, 1 error (1 memory, 2 budget, 3 bytecode, 4 stream, 5 tabled term), 2 budget, 3 tables,
4 key length, 5 key variables, 6 map size, 7 command, 8-10 arguments, 11 result, 12 state out, 13 the stream,
34 the table of constant terms, 14 planted defects (bit 1 mplus without its swap, bit 2 unify takes a pair's rest first), 15-23 the sizes of
H, S, C, EV, K, MP, OC, B, RS; depth-first mode: 24 on, 25 goals, 26 log, 27 variables, 28 choice points, 29 trail
top, 30 frame, 32-33 the sizes of CP and TR.

Commands: 1 init (R8 heap base; R12 the empty state), 2 start (relation R8, arguments R9, state R10),
3 next answer (R11 1 with its state in R12, else 0), 4 unify R8 and R9 under the substitution R10, 5 reroot
to version R8 (so `B` holds its bindings, for the host to read), 6 run relation 0 depth-first to its first
answer (R11 1 with its state in R12, else 0), 7 its next answer.
-/
namespace KanrenSlang.Search
open LeanSlang

abbrev E := SlangExpr
abbrev St := SlangStmt
instance : Add E := ⟨.bin "+"⟩
instance : Sub E := ⟨.bin "-"⟩
instance : Mul E := ⟨.bin "*"⟩
instance : OfNat E k := ⟨.var (toString k)⟩
def v (s : String) : E := .var s
def c (f : String) (a : List E) : E := .call f a
def eqE (a b : E) : E := .bin "==" a b
def neE (a b : E) : E := .bin "!=" a b
def ltE (a b : E) : E := .bin "<" a b
def leE (a b : E) : E := .bin "<=" a b
def gtE (a b : E) : E := .bin ">" a b
def andE (a b : E) : E := .bin "&&" a b
def orE (a b : E) : E := .bin "||" a b
def band (a b : E) : E := .bin "&" a b
infix:50 " =? " => eqE
infix:50 " !=? " => neE
infix:50 " <? " => ltE
infix:50 " <=? " => leE
infix:50 " >? " => gtE
infixr:35 " &&? " => andE
infixr:30 " ||? " => orE
def tern (q a b : E) : E := .ternary q a b
def set (a b : E) : St := .assign a b
infixr:20 " ≔ " => set
def I : SlangType := .scalar .int
def I64 : SlangType := .named "int64_t"
def F64 : SlangType := .named "double"
def int (n : String) (e : E) : St := .declare I n (some e)
def iff (q : E) (t e : List St) : St := .ifThen q t e
def when (q : E) (t : List St) : St := .ifThen q t []
def loop (q : E) (b : List St) : St := .whileLoop q b
def ret (e : E) : St := .ret (some e)
def retv : St := .ret none
def run (e : E) : St := .expr e
/-- `if q1 { b1 } else if q2 { b2 } ... else { d }` -/
def cond : List (E × List St) → List St → St
  | [], d => iff (.litBool true) d []
  | [(q, b)], d => iff q b d
  | (q, b) :: rest, d => iff q b [cond rest d]

def buf (n : String) (i : E) : E := .index (v n) i
def H := buf "H"
def W := buf "W"
def R := buf "R"
def S := buf "S"
def C := buf "C"
def EV := buf "EV"
def K := buf "K"
def KV := buf "KV"
def MP := buf "MP"
def OC := buf "OC"
def B := buf "B"
def RS := buf "RS"
def CP := buf "CP"
def TR := buf "TR"
def ok0 : E := R 1 =? 0

-- term tags, stream kinds, goals, constants, arithmetic (vkr.h)
def TV : E := 1
def TI : E := 2
def TF : E := 3
def TB : E := 4
def TS : E := 5
def TN : E := 6
def TP : E := 7
def sNIL : E := 1
def sCONS : E := 2
def sIMM : E := 3
def sMPLUS : E := 4
def sBIND : E := 5
def sCALL : E := 6
def sWAIT : E := 7
def sREUSE : E := 8
def sMASTER : E := 9
def fMPLUSB : E := 20
def ROOT : E := 8
def NILT : E := 16
def SNIL : E := 24
def JUNK : E := 64

structure P where
  name : String
  ty : SlangType := I
  io : Bool := false
def p (n : String) : P := { name := n }
def pio (n : String) : P := { name := n, io := true }
def fnT (ty : SlangType) (name : String) (ps : List P) (body : List St) : SlangFunctionDecl :=
  { retType := ty, name
    params := ps.map fun q => { name := q.name, type := q.ty, qualifier := if q.io then .qInOut else .qIn }
    body }
def fn := fnT I
def fnv := fnT (.named "void")
def die (code : E) : St := run (c "die" [code])

def dieF := fnv "die" [p "code"] [when ok0 [R 1 ≔ v "code"]]
def allocF :=
  let t := v "t"; let n := v "n"
  fn "alloc" [p "n"] [int "t" (R 0), when (t + n >? R 15) [die 1, ret JUNK], R 0 ≔ t + n, ret t]
def mkF :=
  let t := v "t"
  fn "mk" [p "tag"] [int "t" (c "alloc" [4]), H t ≔ v "tag", H (t + 1) ≔ 0, ret t]
def ld64F := fnT I64 "ld64" [p "a"]
  [ret (c "int64_t" [.bin "|" (c "uint64_t" [c "uint" [H (v "a")]]) (.bin "<<" (c "uint64_t" [c "uint" [H (v "a" + 1)]]) 32)])]
def st64F := fnv "st64" [p "a", { name := "x", ty := I64 }]
  [H (v "a") ≔ c "int" [c "uint" [c "uint64_t" [v "x"]]],
   H (v "a" + 1) ≔ c "int" [c "uint" [.bin ">>" (c "uint64_t" [v "x"]) 32]]]
def ldfF := fnT F64 "ldf" [p "a"] [ret (c "asdouble" [c "uint" [H (v "a")], c "uint" [H (v "a" + 1)]])]
def stfF := fnv "stf" [p "a", { name := "x", ty := F64 }]
  [.declare (.scalar .uint) "lo" none, .declare (.scalar .uint) "hi" none,
   run (c "asuint" [v "x", v "lo", v "hi"]), H (v "a") ≔ c "int" [v "lo"], H (v "a" + 1) ≔ c "int" [v "hi"]]

/-- Make version `v0` the root: reverse the diffs from it to the current root, nearest the root first. -/
def rerootF :=
  let sp := v "sp"; let x := v "x"; let d := v "d"; let r := v "r"; let i := v "i"; let old := v "old"
  fnv "reroot" [p "v0"] [
    when (H (v "v0") =? 1) [retv],
    int "sp" 0, int "x" (v "v0"),
    loop (H x =? 2 &&? ok0) [when (sp >? R 23 - 1) [die 1, retv], RS sp ≔ x, sp ≔ sp + 1, x ≔ H (x + 3)],
    loop (sp >? 0 &&? ok0) [
      sp ≔ sp - 1, int "d" (RS sp), int "r" (H (d + 3)), int "i" (H (d + 1)),
      int "old" (B i), B i ≔ H (d + 2),
      H r ≔ 2, H (r + 1) ≔ i, H (r + 2) ≔ old, H (r + 3) ≔ d, H d ≔ 1]]
/-- Follows bindings until an unbound variable or a non-variable: one read per binding, in the root. Version 0
    is the empty substitution (copy_term's templates, whose variables are never bound). -/
def walkF :=
  let t := v "t"; let b := v "b"; let id := v "id"
  fn "walk" [p "t0", p "s"] [
    when (v "s" !=? 0) [run (c "reroot" [v "s"])],
    int "t" (v "t0"),
    loop (H t =? TV &&? ok0) [
      when (v "s" =? 0 &&? R 24 =? 0) [ret t],
      int "id" (H (t + 1)),
      when (id <? 0 ||? id >? R 22 - 1) [ret t],
      int "b" (B id),
      when (b =? 0) [ret t],
      t ≔ b],
    ret t]
/-- Version `s` with variable `x` bound to `t`: the new version is the root, and `s` becomes a diff to it. -/
def extF :=
  let n := v "n"; let s := v "s"; let x := v "x"
  fn "ext" [p "s", p "x", p "t"] [
    when (x <? 0 ||? x >? R 22 - 1) [die 1, ret s],
    when (R 24 =? 1) [
      when (R 29 >? R 33 - 1) [die 1, ret s],
      B x ≔ v "t", TR (R 29) ≔ x, R 29 ≔ R 29 + 1, ret s],
    run (c "reroot" [s]),
    int "n" (c "alloc" [4]), H n ≔ 1, H (n + 1) ≔ 0, H (n + 2) ≔ 0, H (n + 3) ≔ 0,
    int "old" (B x), B x ≔ v "t",
    H s ≔ 2, H (s + 1) ≔ x, H (s + 2) ≔ v "old", H (s + 3) ≔ n,
    ret n]

/-- Whether the variable `vid` occurs in `t0` under `s`: the occurs check, so every term stays a finite tree. -/
def occursF :=
  let sp := v "sp"; let t := v "t"
  fn "occurs" [p "vid", p "t0", p "s"] [
    int "sp" 1, OC 0 ≔ v "t0",
    loop (sp >? 0 &&? ok0) [
      sp ≔ sp - 1, int "t" (c "walk" [OC sp, v "s"]),
      cond [
        (H t =? TV, [when (H (t + 1) =? v "vid") [ret 1]]),
        (H t =? TP, [when (sp + 2 >? R 21) [die 1, ret 1], OC sp ≔ H (t + 3), OC (sp + 1) ≔ H (t + 2), sp ≔ sp + 2])] []],
    ret 0]

/-- microKanren's unify with the occurs check: binds the walked variable side, a pair's first before its rest; on
    failure the caller keeps its old substitution, so nothing is undone. -/
def unifyF :=
  let sp := v "sp"; let u := v "u"; let w := v "w"; let tu := v "tu"; let tw := v "tw"; let s := v "s"
  fn "unify" [p "u0", p "v0", pio "s"] [
    int "sp" 1, S 0 ≔ v "u0", S 1 ≔ v "v0",
    loop (sp >? 0 &&? ok0) [
      sp ≔ sp - 1,
      int "u" (c "walk" [S (2 * sp), s]), int "w" (c "walk" [S (2 * sp + 1), s]),
      int "tu" (H u), int "tw" (H w),
      cond [
        ((tu =? TV &&? tw =? TV) &&? H (u + 1) =? H (w + 1), []),
        (tu =? TV, [when (tw =? TP &&? c "occurs" [H (u + 1), w, s] =? 1) [ret 0], s ≔ c "ext" [s, H (u + 1), w]]),
        (tw =? TV, [when (tu =? TP &&? c "occurs" [H (w + 1), u, s] =? 1) [ret 0], s ≔ c "ext" [s, H (w + 1), u]]),
        (tu !=? tw, [ret 0]),
        (tu =? TI ||? tu =? TF, [when (H (u + 2) !=? H (w + 2) ||? H (u + 3) !=? H (w + 3)) [ret 0]]),
        (tu =? TB ||? tu =? TS, [when (H (u + 1) !=? H (w + 1)) [ret 0]]),
        (tu =? TP, [
          when (2 * sp + 4 >? R 16) [die 1, ret 0],
          iff (band (R 14) 2 =? 0)
            [S (2 * sp) ≔ H (u + 3), S (2 * sp + 1) ≔ H (w + 3), S (2 * sp + 2) ≔ H (u + 2), S (2 * sp + 3) ≔ H (w + 2)]
            [S (2 * sp) ≔ H (u + 2), S (2 * sp + 1) ≔ H (w + 2), S (2 * sp + 2) ≔ H (u + 3), S (2 * sp + 3) ≔ H (w + 3)],
          sp ≔ sp + 2])] []],
    ret 1]

def konstF :=
  let k := v "k"; let t := v "t"; let kind := v "kind"
  fn "konst_new" [p "i"] [
    int "k" (5 + 3 * W 1 + 3 * v "i"), int "kind" (W k), int "t" 0,
    cond [
      (kind =? 1, [t ≔ c "mk" [TI], H (t + 2) ≔ W (k + 1), H (t + 3) ≔ W (k + 2)]),
      (kind =? 2, [t ≔ c "mk" [TF], H (t + 2) ≔ W (k + 1), H (t + 3) ≔ W (k + 2)]),
      (kind =? 3, [t ≔ c "mk" [TB], H (t + 1) ≔ tern (W (k + 1) !=? 0) 1 0])]
      [t ≔ c "mk" [TS], H (t + 1) ≔ W (k + 1)],
    ret t]

/-- Constant `i`'s term: built once, at init, and shared (terms are immutable). -/
def konstSharedF := fn "konst" [p "i"] [ret (H (R 34 + v "i"))]

/-- A term template instantiated in a frame; `pc` advances past it. Holes are heap addresses still to fill. -/
def instF :=
  let sp := v "sp"; let pc := v "pc"; let k := v "k"; let t := v "t"; let hole := v "hole"
  fn "inst" [pio "pc", p "frame"] [
    int "sp" 1, S 0 ≔ ROOT,
    loop (sp >? 0 &&? ok0) [
      sp ≔ sp - 1, int "hole" (S sp), int "k" (W pc), pc ≔ pc + 1, int "t" NILT,
      cond [
        (k =? 1, [t ≔ H (v "frame" + W pc), pc ≔ pc + 1]),
        (k =? 2, [t ≔ c "konst" [W pc], pc ≔ pc + 1]),
        (k =? 4, [t ≔ NILT])]
        [when (sp + 2 >? R 16) [die 1, ret NILT],
         t ≔ c "mk" [TP], S sp ≔ t + 3, S (sp + 1) ≔ t + 2, sp ≔ sp + 2],
      H hole ≔ t],
    ret (H ROOT)]
def skipTermF :=
  let n := v "pending"; let pc := v "pc"; let k := v "k"
  fnv "skip_term" [pio "pc"] [
    int "pending" 1,
    loop (n >? 0) [
      n ≔ n - 1, int "k" (W pc), pc ≔ pc + 1,
      cond [(k =? 1 ||? k =? 2, [pc ≔ pc + 1]), (k =? 3, [n ≔ n + 2])] []]]
def skipGoalF :=
  let n := v "pending"; let pc := v "pc"; let op := v "op"; let m := v "m"
  let sk : St := run (c "skip_term" [pc])
  fn "skip_goal" [p "pc0"] [
    int "pc" (v "pc0"), int "pending" 1,
    loop (n >? 0 &&? ok0) [
      n ≔ n - 1, int "op" (W pc), pc ≔ pc + 1,
      cond [
        (op =? 1 ||? op =? 2, []),
        (op =? 3 ||? op =? 4, [sk, sk]),
        (op =? 5 ||? op =? 6, [pc ≔ pc + 1 + W pc, n ≔ n + 1]),
        (op =? 7 ||? op =? 9, [pc ≔ pc + 1, int "m" (W pc), pc ≔ pc + 1, loop (m >? 0) [m ≔ m - 1, sk]]),
        (op =? 8, [pc ≔ pc + 1, sk, sk, sk]),
        (op =? 10 ||? op =? 11, [pc ≔ pc + 1, sk])]
        [die 3, ret pc]],
    ret pc]

-- streams
def snF :=
  let s := v "s"; let i := v "i"
  fn "sn" [p "kind"] [int "s" (c "alloc" [10]), int "i" 0, loop (i <? 10) [H (s + i) ≔ 0, i ≔ i + 1], H s ≔ v "kind", ret s]
def cpF :=
  let i := v "i"
  fnv "cp" [p "d", p "src", p "n"] [int "i" 0, loop (i <? v "n") [H (v "d" + i) ≔ H (v "src" + i), i ≔ i + 1]]
def unitF := fn "unit" [p "st"] [int "s" (c "sn" [sCONS]), H (v "s" + 1) ≔ v "st", H (v "s" + 2) ≔ SNIL, ret (v "s")]
def mplusF := fn "mplus" [p "a", p "b"] [int "s" (c "sn" [sMPLUS]), H (v "s" + 2) ≔ v "a", H (v "s" + 3) ≔ v "b", ret (v "s")]
def bindF := fn "bind" [p "a", p "g", p "f"]
  [int "s" (c "sn" [sBIND]), H (v "s" + 2) ≔ v "a", H (v "s" + 4) ≔ v "g", H (v "s" + 5) ≔ v "f", ret (v "s")]
def immF := fn "imm" [p "a"] [int "s" (c "sn" [sIMM]), H (v "s" + 2) ≔ v "a", ret (v "s")]
def dupStateF := fn "dup_state" [p "st"] [int "n" (c "alloc" [4]), run (c "cp" [v "n", v "st", 4]), ret (v "n")]
def withSubF := fn "with_sub" [p "st", p "sub"] [int "n" (c "dup_state" [v "st"]), H (v "n") ≔ v "sub", ret (v "n")]

-- variant keys: a term's canonical words, variables numbered by first appearance
def kputF := fnv "kput" [p "x"] [when (R 4 >? R 19 - 1) [die 1, retv], K (R 4) ≔ v "x", R 4 ≔ R 4 + 1]
def keyTermF :=
  let sp := v "sp"; let t := v "t"; let tag := v "tag"; let i := v "i"
  let put (e : E) : St := run (c "kput" [e])
  fnv "key_term" [p "t0", p "s"] [
    int "sp" 1, S 0 ≔ v "t0",
    loop (sp >? 0 &&? ok0) [
      sp ≔ sp - 1, int "t" (c "walk" [S sp, v "s"]), int "tag" (H t), put tag,
      cond [
        (tag =? TV, [
          int "i" 0,
          loop ((i <? R 5 &&? i <? 1024) &&? KV i !=? t) [i ≔ i + 1],
          when (i =? R 5) [when (i <? 1024) [KV i ≔ t], R 5 ≔ R 5 + 1],
          put i]),
        (tag =? TI ||? tag =? TF, [put (H (t + 2)), put (H (t + 3))]),
        (tag =? TB ||? tag =? TS, [put (H (t + 1))]),
        (tag =? TP, [when (sp + 2 >? R 16) [die 1, retv], S sp ≔ H (t + 3), S (sp + 1) ≔ H (t + 2), sp ≔ sp + 2])] []]]
def keyArgsF :=
  let i := v "i"
  fnv "key_args" [p "args", p "n", p "s"] [
    R 4 ≔ 0, R 5 ≔ 0, int "i" 0,
    loop (i <? v "n") [run (c "key_term" [H (v "args" + i), v "s"]), i ≔ i + 1],
    when (R 5 >? 1024) [die 5]]
def keyEqF :=
  let i := v "i"
  fn "key_eq" [p "k", p "len"] [
    when (v "len" !=? R 4) [ret 0], int "i" 0,
    loop (i <? v "len") [when (H (v "k" + i) !=? K i) [ret 0], i ≔ i + 1], ret 1]
def keyCopyF :=
  let i := v "i"; let k := v "k"
  fn "key_copy" [] [int "k" (c "alloc" [R 4 + 1]), int "i" 0, loop (i <? R 4 &&? ok0) [H (k + i) ≔ K i, i ≔ i + 1], ret k]

/-- A term copied with its unbound variables replaced: by template slots (id `slot | 1<<31`) to store, or by fresh
    variables of `st` to reuse. The map `MP` (size `R6`) is kept across the arguments of one answer. -/
def copyTermF :=
  let sp := v "sp"; let t := v "t"; let r := v "r"; let i := v "i"; let found := v "found"; let nv := v "nv"
  let pp := v "pp"; let st := v "st"
  fn "copy_term" [p "t0", p "s", p "st", p "store"] [
    int "sp" 1, S 0 ≔ ROOT, S 1 ≔ v "t0",
    loop (sp >? 0 &&? ok0) [
      sp ≔ sp - 1, int "hole" (S (2 * sp)), int "t" (c "walk" [S (2 * sp + 1), v "s"]), int "r" t,
      cond [
        (H t =? TV, [
          int "i" 0, int "found" 0,
          loop (i <? R 6 &&? found =? 0) [when (MP (2 * i) =? t) [r ≔ MP (2 * i + 1), found ≔ 1], i ≔ i + 1],
          when (found =? 0) [
            when (2 * R 6 + 2 >? R 20) [die 1, ret NILT],
            int "nv" (c "mk" [TV]),
            iff (v "store" !=? 0) [H (nv + 1) ≔ c "int" [.bin "|" (c "uint" [R 6]) (v "2147483648u")]]
              [H (nv + 1) ≔ H (st + 1), H (st + 1) ≔ H (st + 1) + 1],
            MP (2 * R 6) ≔ t, MP (2 * R 6 + 1) ≔ nv, R 6 ≔ R 6 + 1, r ≔ nv]]),
        (H t =? TP, [
          when (2 * sp + 4 >? R 16) [die 1, ret NILT],
          int "pp" (c "mk" [TP]), r ≔ pp,
          S (2 * sp) ≔ pp + 3, S (2 * sp + 1) ≔ H (t + 3), S (2 * sp + 2) ≔ pp + 2, S (2 * sp + 3) ≔ H (t + 2),
          sp ≔ sp + 2])] [],
      H (v "hole") ≔ r],
    ret (H ROOT)]
def tableFindF :=
  let e := v "e"
  fn "table_find" [p "rel", p "args", p "n", p "s"] [
    run (c "key_args" [v "args", v "n", v "s"]), int "e" (R 3),
    loop (e !=? 0) [when (H e =? v "rel" &&? c "key_eq" [H (e + 2), H (e + 3)] =? 1) [ret e], e ≔ H (e + 9)],
    ret 0]

-- waiting streams: consumers suspended on a table until it grows
def wait1F :=
  let w := v "w"; let a := v "arr"; let x := v "x"
  fn "wait1" [p "e", p "seen", p "f"] [
    int "w" (c "sn" [sWAIT]), int "arr" (c "alloc" [1]), H (w + 8) ≔ a, H (w + 9) ≔ 1,
    int "x" (c "alloc" [3]), H x ≔ v "e", H (x + 1) ≔ v "seen", H (x + 2) ≔ v "f", H a ≔ x, ret w]
/-- A ready consumer resumes; the rest keep waiting behind it. 0 when none is ready. -/
def waitResumeF :=
  let w := v "w"; let i := v "i"; let j := v "j"; let nw := v "nw"; let arr := v "arr"; let x := v "x"
  let rest := v "rest"; let ra := v "ra"; let cnt := v "cnt"
  fn "wait_resume" [p "w"] [
    int "nw" (H (w + 9)), int "arr" (H (w + 8)), int "i" 0,
    loop (i <? nw) [
      int "x" (H (arr + i)),
      when (H (H x + 7) !=? H (x + 1)) [
        when (nw =? 1) [ret (H (x + 2))],
        int "rest" (c "sn" [sWAIT]), int "ra" (c "alloc" [nw]), H (rest + 8) ≔ ra, int "cnt" 0, int "j" 0,
        loop (j <? nw &&? ok0) [when (j !=? i) [H (ra + cnt) ≔ H (arr + j), cnt ≔ cnt + 1], j ≔ j + 1],
        H (rest + 9) ≔ cnt, ret (c "mplus" [H (x + 2), rest])],
      i ≔ i + 1],
    ret 0]
def waitMergeF :=
  let w := v "w"; let i := v "i"; let arr := v "arr"; let na := v "na"; let nb := v "nb"
  fn "wait_merge" [p "a", p "b"] [
    int "w" (c "sn" [sWAIT]), int "na" (H (v "a" + 9)), int "nb" (H (v "b" + 9)),
    int "arr" (c "alloc" [na + nb]), H (w + 8) ≔ arr, H (w + 9) ≔ na + nb, int "i" 0,
    loop (i <? na &&? ok0) [H (arr + i) ≔ H (H (v "a" + 8) + i), i ≔ i + 1], i ≔ 0,
    loop (i <? nb &&? ok0) [H (arr + na + i) ≔ H (H (v "b" + 8) + i), i ≔ i + 1],
    ret w]
/-- Each suspended consumer of `w`, wrapped in a stream of `kind` (bind or master) over its own. -/
def waitMapF :=
  let r := v "r"; let i := v "i"; let arr := v "arr"; let nw := v "nw"; let x := v "x"; let f := v "f"
  fn "wait_map" [p "w", p "kind", p "goal", p "frame", p "entry"] [
    int "r" (c "sn" [sWAIT]), int "nw" (H (v "w" + 9)), int "arr" (c "alloc" [nw]),
    H (r + 8) ≔ arr, H (r + 9) ≔ nw, int "i" 0,
    loop (i <? nw &&? ok0) [
      int "x" (c "alloc" [3]), run (c "cp" [x, H (H (v "w" + 8) + i), 3]),
      int "f" (c "sn" [v "kind"]), H (f + 2) ≔ H (x + 2), H (f + 4) ≔ v "goal", H (f + 5) ≔ v "frame",
      H (f + 6) ≔ v "entry", H (x + 2) ≔ f, H (arr + i) ≔ x, i ≔ i + 1],
    ret r]

/-- KHR arithmetic on two walked terms `x`, `y`: the result term, or 0 when it does not apply (an operand not a
    number, mixed types, float division). -/
def arithF :=
  let x := v "x"; let y := v "y"; let tx := v "tx"; let ty := v "ty"; let r := v "r"; let aop := v "aop"
  let a := v "a"; let b := v "b"; let q := v "q"
  fn "arith" [p "aop", p "x", p "y"] [
    int "tx" (H x), int "ty" (H y), int "r" 0,
      when ((tx =? TI ||? tx =? TF) &&? tx =? ty) [
        cond [
          (aop =? 4 ||? aop =? 5, [
            r ≔ c "mk" [TB],
            iff (tx =? TI)
              [.declare I64 "a" (some (c "ld64" [x + 2])), .declare I64 "b" (some (c "ld64" [y + 2])),
               H (r + 1) ≔ tern (aop =? 4) (tern (a <? b) 1 0) (tern (a <=? b) 1 0)]
              [.declare F64 "a" (some (c "ldf" [x + 2])), .declare F64 "b" (some (c "ldf" [y + 2])),
               H (r + 1) ≔ tern (aop =? 4) (tern (a <? b) 1 0) (tern (a <=? b) 1 0)]]),
          (tx =? TI, [
            -- KHR_interactivity's int: 32-bit two's complement, wrapping (unsigned arithmetic, since signed
            -- overflow is undefined in C++); division truncates, by zero gives 0, INT_MIN / -1 is INT_MIN
            r ≔ c "mk" [TI], int "a" (H (x + 2)), int "b" (H (y + 2)), int "q" 0,
            let u (e : E) : E := c "uint" [e]
            cond [
              (aop =? 1, [q ≔ c "int" [u a + u b]]), (aop =? 2, [q ≔ c "int" [u a - u b]]),
              (aop =? 3, [q ≔ c "int" [u a * u b]]),
              (b =? 0, []),
              ((a =? v "(-2147483647 - 1)") &&? b =? v "(-1)", [when (aop =? 6) [q ≔ a]]),
              (aop =? 6, [q ≔ .bin "/" a b])]
              [q ≔ .bin "%" a b],
            H (r + 2) ≔ q, H (r + 3) ≔ tern (q <? 0) (v "(-1)") 0]),
          (aop =? 6 ||? aop =? 7, [])]
          [r ≔ c "mk" [TF],
           .declare F64 "a" (some (c "ldf" [x + 2])), .declare F64 "b" (some (c "ldf" [y + 2])),
           .declare F64 "q" (some (a * b)),
           when (aop =? 1) [q ≔ a + b], when (aop =? 2) [q ≔ a - b],
           run (c "stf" [r + 2, q])]],
    ret r]

/-- The goal at `pc0` in `frame` and `st`, to a stream. Conjunction and disjunction keep their pending halves on
    `EV`: [5, second goal] binds the first's stream, [6, second goal] then [7, first stream] build the mplus. -/
def evalF :=
  let sp := v "sp"; let pc := v "pc"; let mode := v "mode"; let res := v "res"; let op := v "op"; let st := v "st"
  let frame := v "frame"; let sub := v "sub"; let okv := v "ok"; let fk := v "fk"; let fv := v "fv"
  let x := v "x"; let y := v "y"; let z := v "z"; let tx := v "tx"; let ty := v "ty"; let r := v "r"
  let aop := v "aop"; let a := v "a"; let b := v "b"; let q := v "q"; let i := v "i"; let n := v "n"
  let l := v "l"; let terms := v "terms"; let ns := v "ns"; let bb := v "bb"; let tt := v "tt"
  let push (k e : E) : List St := [when (sp + 2 >? R 18) [die 1, ret SNIL], EV sp ≔ k, EV (sp + 1) ≔ e, sp ≔ sp + 2]
  let unitIf : List St := [iff (okv =? 1) [res ≔ c "unit" [c "with_sub" [st, sub]]] [res ≔ SNIL]]
  fn "eval" [p "pc0", p "frame", p "st"] [
    int "sp" 0, int "pc" (v "pc0"), int "mode" 0, int "res" SNIL,
    loop ok0 [
      iff (mode =? 0) [
        when (R 2 =? 0) [die 2, ret SNIL], R 2 ≔ R 2 - 1,
        int "op" (W pc), pc ≔ pc + 1, mode ≔ 1, res ≔ SNIL,
        cond [
          (op =? 1, [res ≔ c "unit" [st]]),
          (op =? 2, []),
          (op =? 3 ||? op =? 4, [
            int "x" (c "inst" [pc, frame]), int "y" (c "inst" [pc, frame]), int "sub" (H st),
            int "ok" (c "unify" [x, y, sub]),
            iff (op =? 3) unitIf [iff (okv =? 1) [res ≔ SNIL] [res ≔ c "unit" [st]]]]),
          (op =? 5 ||? op =? 6, push op (pc + 1 + W pc) ++ [pc ≔ pc + 1, mode ≔ 0]),
          (op =? 7, [
            int "r" (W pc), int "n" (W (pc + 1)), pc ≔ pc + 2, int "a" (c "alloc" [n + 1]), int "i" 0,
            loop (i <? n &&? ok0) [int "tt" (c "inst" [pc, frame]), H (a + i) ≔ tt, i ≔ i + 1],
            int "q" (c "sn" [sCALL]), H (q + 4) ≔ r, H (q + 5) ≔ a, H (q + 1) ≔ st, res ≔ c "imm" [q]]),
          (op =? 8, [
            int "aop" (W pc), pc ≔ pc + 1,
            int "x" (c "walk" [c "inst" [pc, frame], H st]), int "y" (c "walk" [c "inst" [pc, frame], H st]),
            int "z" (c "inst" [pc, frame]), int "r" (c "arith" [aop, x, y]),
            when (r !=? 0) ([int "sub" (H st), int "ok" (c "unify" [z, r, sub])] ++ unitIf)]),
          (op =? 9, [
            int "l" (c "alloc" [4]), H l ≔ W pc, H (l + 1) ≔ W (pc + 1), pc ≔ pc + 2, int "n" (H (l + 1)),
            int "terms" (c "alloc" [n + 1]), H (l + 2) ≔ terms, int "i" 0,
            loop (i <? n &&? ok0) [int "tt" (c "inst" [pc, frame]), H (terms + i) ≔ tt, i ≔ i + 1],
            H (l + 3) ≔ H (st + 3), int "ns" (c "dup_state" [st]), H (ns + 3) ≔ l, res ≔ c "unit" [ns]]),
          (op =? 10, [
            int "bb" (c "alloc" [3]), H bb ≔ W pc, pc ≔ pc + 1, int "tt" (c "inst" [pc, frame]),
            H (bb + 1) ≔ c "walk" [tt, H st], H (bb + 2) ≔ H (st + 2),
            int "ns" (c "dup_state" [st]), H (ns + 2) ≔ bb, res ≔ c "unit" [ns]]),
          (op =? 11, [
            int "i" (W pc), pc ≔ pc + 1, int "tt" (c "inst" [pc, frame]), int "bb" (H (st + 2)),
            loop (bb !=? 0 &&? H bb !=? i) [bb ≔ H (bb + 2)],
            int "x" NILT, when (bb !=? 0) [x ≔ H (bb + 1)],
            int "sub" (H st), int "ok" (c "unify" [tt, x, sub])] ++ unitIf)]
          [die 3, ret SNIL]]
        [when (sp =? 0) [ret res],
         sp ≔ sp - 2, int "fk" (EV sp), int "fv" (EV (sp + 1)),
         cond [
           (fk =? 5, [res ≔ c "bind" [res, fv, frame]]),
           (fk =? 6, [EV sp ≔ 7, EV (sp + 1) ≔ res, sp ≔ sp + 2, pc ≔ fv, mode ≔ 0])]
           [res ≔ c "mplus" [fv, res]]]],
    ret SNIL]

/-- A stream computed to NIL, CONS, IMM or WAIT. `C` holds [kind, node, saved] for each stream whose own
    stream is being computed first (mplus, its second half, bind, master). -/
def whnfF :=
  let sp := v "sp"; let cur := v "cur"; let mode := v "mode"; let res := v "res"; let k := v "k"
  let fk := v "fk"; let node := v "node"; let saved := v "saved"; let a := v "a"; let ak := v "ak"
  let r := v "r"; let cs := v "cs"; let b := v "b"; let bk := v "bk"; let g := v "g"; let f := v "f"
  let m := v "m"; let e := v "e"; let n := v "n"; let rest := v "rest"; let ast := v "ast"; let asub := v "asub"
  let cached := v "cached"; let i := v "i"; let cap := v "cap"; let nn := v "nn"; let na := v "na"
  let nk := v "nk"; let nl := v "nl"; let kk := v "kk"; let found := v "found"; let st := v "st"
  let sub := v "sub"; let okv := v "ok"; let nx := v "nx"; let rel := v "rel"; let base := v "base"
  let w0 := v "w0"; let np := v "np"; let ns := v "ns"; let body := v "body"; let args := v "args"
  let cst := v "cst"; let tv := v "tv"; let ct := v "ct"; let e2 := v "e2"
  let push (kind nd sv : E) : List St :=
    [when (sp + 3 >? R 17) [die 1, ret SNIL], C sp ≔ kind, C (sp + 1) ≔ nd, C (sp + 2) ≔ sv, sp ≔ sp + 3]
  let frameFill : List St := [
    int "f" (c "alloc" [ns + 1]), int "st" (c "dup_state" [cst]), int "i" 0,
    loop (i <? ns &&? ok0) [
      iff (i <? np) [H (f + i) ≔ H (args + i)]
        [int "tv" (c "mk" [TV]), H (tv + 1) ≔ H (st + 1), H (st + 1) ≔ H (st + 1) + 1, H (f + i) ≔ tv],
      i ≔ i + 1]]
  let entryMaster : List St := [
    int "rest" (c "sn" [sMASTER]), run (c "cp" [rest, node, 10]), H (rest + 2) ≔ H (a + 2),
    int "e" (H (node + 6)), int "n" (H (e + 1)), int "ast" (H (a + 1)), int "asub" (H ast),
    run (c "key_args" [H (node + 5), n, asub]),
    int "cached" 0, int "i" 0,
    loop (i <? H (e + 7) &&? cached =? 0) [cached ≔ c "key_eq" [H (H (e + 5) + i), H (H (e + 6) + i)], i ≔ i + 1],
    iff (cached =? 1) [cur ≔ rest, mode ≔ 0] [
      when (H (e + 7) =? H (e + 8)) [
        int "cap" (tern (H (e + 8) !=? 0) (H (e + 8) * 2) 8), int "nn" (tern (n !=? 0) n 1),
        int "na" (c "alloc" [cap * nn]), int "nk" (c "alloc" [cap]), int "nl" (c "alloc" [cap]),
        i ≔ 0, loop (i <? H (e + 7) * n &&? ok0) [H (na + i) ≔ H (H (e + 4) + i), i ≔ i + 1],
        i ≔ 0, loop (i <? H (e + 7) &&? ok0) [H (nk + i) ≔ H (H (e + 5) + i), H (nl + i) ≔ H (H (e + 6) + i), i ≔ i + 1],
        H (e + 4) ≔ na, H (e + 5) ≔ nk, H (e + 6) ≔ nl, H (e + 8) ≔ cap],
      int "kk" (c "key_copy" []), H (H (e + 5) + H (e + 7)) ≔ kk, H (H (e + 6) + H (e + 7)) ≔ R 4,
      R 6 ≔ 0, i ≔ 0,
      loop (i <? n &&? ok0) [
        int "ct" (c "copy_term" [H (H (node + 5) + i), asub, ast, 1]), H (H (e + 4) + H (e + 7) * n + i) ≔ ct, i ≔ i + 1],
      H (e + 7) ≔ H (e + 7) + 1,
      int "cs" (c "sn" [sCONS]), H (cs + 1) ≔ ast, H (cs + 2) ≔ rest, res ≔ cs]]
  fn "whnf" [p "s0"] [
    int "sp" 0, int "cur" (v "s0"), int "mode" 0, int "res" SNIL,
    loop ok0 [
      iff (mode =? 0) [
        when (R 2 =? 0) [die 2, ret SNIL], R 2 ≔ R 2 - 1, int "k" (H cur),
        cond [
          ((k =? sNIL ||? k =? sCONS) ||? (k =? sIMM ||? k =? sWAIT), [res ≔ cur, mode ≔ 1]),
          ((k =? sMPLUS ||? k =? sBIND) ||? k =? sMASTER, push k cur 0 ++ [cur ≔ H (cur + 2)]),
          (k =? sREUSE, [
            -- the consumer's next cached answer, copied with fresh variables and unified with its arguments; as
            -- core.logic's reuse, it reads the answers cached when it starts, and later ones by resuming
            int "e" (H (cur + 6)), int "n" (H (e + 1)), int "found" 0,
            when (H (cur + 3) <? 0) [H (cur + 3) ≔ H (e + 7)],
            loop ((found =? 0 &&? H (cur + 7) <? H (cur + 3)) &&? ok0) [
              int "i" (H (cur + 7)), H (cur + 7) ≔ i + 1,
              int "st" (c "dup_state" [H (cur + 1)]), R 6 ≔ 0, int "sub" (H st), int "ok" 1, int "kk" 0,
              loop (kk <? n &&? okv =? 1) [
                int "ct" (c "copy_term" [H (H (e + 4) + i * n + kk), 0, st, 0]),
                okv ≔ c "unify" [H (H (cur + 5) + kk), ct, sub], kk ≔ kk + 1],
              when (okv =? 1) [
                H st ≔ sub, int "nx" (c "sn" [sREUSE]), run (c "cp" [nx, cur, 10]),
                int "cs" (c "sn" [sCONS]), H (cs + 1) ≔ st, H (cs + 2) ≔ nx, res ≔ cs, mode ≔ 1, found ≔ 1]],
            when (found =? 0) [
              int "nx" (c "sn" [sREUSE]), run (c "cp" [nx, cur, 10]), H (nx + 3) ≔ v "(-1)",
              res ≔ c "wait1" [e, H (cur + 3), nx], mode ≔ 1]]),
          (k =? sCALL, [
            int "rel" (H (cur + 4)), int "base" (5 + 3 * rel), int "w0" (W base),
            int "np" (band w0 2147483647), int "ns" (W (base + 1)), int "body" (W (base + 2)),
            int "args" (H (cur + 5)), int "cst" (H (cur + 1)),
            iff (w0 <? 0) [
              int "e" (c "table_find" [rel, args, np, H cst]),
              iff (e !=? 0) [
                int "r" (c "sn" [sREUSE]), H (r + 6) ≔ e, H (r + 7) ≔ 0, H (r + 5) ≔ args, H (r + 1) ≔ cst,
                H (r + 3) ≔ v "(-1)", cur ≔ r] ([
                int "e2" (c "alloc" [10]), H e2 ≔ rel, H (e2 + 1) ≔ np, int "kk" (c "key_copy" []), H (e2 + 2) ≔ kk,
                H (e2 + 3) ≔ R 4, H (e2 + 4) ≔ 0, H (e2 + 5) ≔ 0, H (e2 + 6) ≔ 0, H (e2 + 7) ≔ 0, H (e2 + 8) ≔ 0,
                H (e2 + 9) ≔ R 3, R 3 ≔ e2] ++ frameFill ++ [
                int "m" (c "sn" [sMASTER]), int "ct" (c "eval" [body, f, st]), H (m + 2) ≔ ct, H (m + 6) ≔ e2,
                H (m + 5) ≔ args, cur ≔ m])]
              (frameFill ++ [cur ≔ c "eval" [body, f, st]])])]
          [die 4, ret SNIL]]
        [when (sp =? 0) [ret res],
         sp ≔ sp - 3, int "fk" (C sp), int "node" (C (sp + 1)), int "saved" (C (sp + 2)), int "a" res, int "ak" (H a),
         cond [
           (fk =? sMPLUS, [cond [
             (ak =? sNIL, [cur ≔ H (node + 3), mode ≔ 0]),
             (ak =? sWAIT, [int "r" (c "wait_resume" [a]),
               iff (r !=? 0) [res ≔ c "imm" [c "mplus" [H (node + 3), r]]]
                 (push fMPLUSB node a ++ [cur ≔ H (node + 3), mode ≔ 0])]),
             (ak =? sIMM, [iff (band (R 14) 1 =? 0) [res ≔ c "imm" [c "mplus" [H (node + 3), H (a + 2)]]]
               [res ≔ c "imm" [c "mplus" [H (a + 2), H (node + 3)]]]])]
             [int "cs" (c "sn" [sCONS]), H (cs + 1) ≔ H (a + 1), int "m" (c "mplus" [H (a + 2), H (node + 3)]),
              H (cs + 2) ≔ m, res ≔ cs]]),
           (fk =? fMPLUSB, [cond [
             (ak =? sWAIT, [res ≔ c "wait_merge" [a, saved]]),
             (ak =? sNIL, [res ≔ saved]),
             (ak =? sIMM, [res ≔ c "imm" [c "mplus" [saved, H (a + 2)]]])]
             [int "cs" (c "sn" [sCONS]), H (cs + 1) ≔ H (a + 1), int "m" (c "mplus" [H (a + 2), saved]),
              H (cs + 2) ≔ m, res ≔ cs]]),
           (fk =? sBIND, [int "g" (H (node + 4)), int "f" (H (node + 5)), cond [
             (ak =? sNIL, [res ≔ SNIL]),
             (ak =? sIMM, [res ≔ c "imm" [c "bind" [H (a + 2), g, f]]]),
             (ak =? sWAIT, [int "r" (c "wait_resume" [a]),
               iff (r !=? 0) [res ≔ c "imm" [c "bind" [r, g, f]]] [res ≔ c "wait_map" [a, sBIND, g, f, 0]]])]
             [int "e" (c "eval" [g, f, H (a + 1)]), int "b" (c "bind" [H (a + 2), g, f]), cur ≔ c "mplus" [e, b], mode ≔ 0]])]
           [cond [
             (ak =? sNIL, [res ≔ SNIL]),
             (ak =? sIMM, [int "m" (c "sn" [sMASTER]), run (c "cp" [m, node, 10]), H (m + 2) ≔ H (a + 2), res ≔ c "imm" [m]]),
             (ak =? sWAIT, [int "r" (c "wait_resume" [a]),
               iff (r !=? 0) [int "m" (c "sn" [sMASTER]), run (c "cp" [m, node, 10]), H (m + 2) ≔ r, res ≔ c "imm" [m]]
                 [res ≔ c "wait_map" [a, sMASTER, 0, H (node + 5), H (node + 6)]]])]
             entryMaster]]],
    ret SNIL]


/-- A goal stack node: [pc, next]. -/
def pushF := fn "push" [p "pc", p "next"] [int "n" (c "alloc" [2]), H (v "n") ≔ v "pc", H (v "n" + 1) ≔ v "next", ret (v "n")]

/-- Depth-first mode: run until an answer (R11 = 1, its state in R12) or the end (R11 = 0). With `resume`, it first
    backtracks from the last answer. -/
def dfsF :=
  let gs := v "gs"; let lg := v "lg"; let vars := v "vars"; let frame := v "frame"; let go := v "go"; let pc := v "pc"
  let bt := v "bt"; let k := v "k"; let op := v "op"; let x := v "x"; let y := v "y"; let z := v "z"; let r := v "r"
  let okv := v "ok"; let tm := v "tm"; let g2 := v "g2"; let l := v "l"; let n := v "n"; let i := v "i"
  let terms := v "terms"; let bb := v "bb"; let tt := v "tt"; let st := v "st"; let aop := v "aop"
  let undo (mark : E) : St := loop (R 29 >? mark) [R 29 ≔ R 29 - 1, B (TR (R 29)) ≔ 0]
  fn "dfs" [p "resume"] [
    int "gs" (R 25), int "lg" (R 26), int "vars" (R 27), int "frame" (R 30), int "go" 1, int "pc" 0,
    int "bt" (v "resume"), R 11 ≔ 0, int "s0" 0,
    loop (go =? 1 &&? ok0) [
      iff (bt =? 1) [
        bt ≔ 0,
        iff (R 28 =? 0) [go ≔ 0] [
          R 28 ≔ R 28 - 6, int "k" (R 28), undo (CP (k + 2)),
          R 0 ≔ CP (k + 3), lg ≔ CP (k + 4), vars ≔ CP (k + 5),
          gs ≔ c "push" [CP k, CP (k + 1)]]] [
        iff (gs =? 0) [
          int "st" (c "alloc" [4]), H st ≔ 0, H (st + 1) ≔ 0, H (st + 2) ≔ vars, H (st + 3) ≔ lg,
          R 12 ≔ st, R 11 ≔ 1, go ≔ 0] [
          when (R 2 =? 0) [die 2, ret 0], R 2 ≔ R 2 - 1,
          pc ≔ H gs, gs ≔ H (gs + 1), int "op" (W pc), pc ≔ pc + 1,
          cond [
            (op =? 1, []),
            (op =? 2, [bt ≔ 1]),
            (op =? 3 ||? op =? 4, [
              int "x" (c "inst" [pc, frame]), int "y" (c "inst" [pc, frame]), int "tm" (R 29),
              int "ok" (c "unify" [x, y, v "s0"]),
              iff (op =? 4) [undo tm, when (okv =? 1) [bt ≔ 1]] [when (okv =? 0) [bt ≔ 1]]]),
            (op =? 5, [int "g2" (pc + 1 + W pc), pc ≔ pc + 1, gs ≔ c "push" [pc, c "push" [g2, gs]]]),
            (op =? 6, [
              int "g2" (pc + 1 + W pc), pc ≔ pc + 1,
              when (R 28 + 6 >? R 32) [die 1, ret 0],
              CP (R 28) ≔ g2, CP (R 28 + 1) ≔ gs, CP (R 28 + 2) ≔ R 29, CP (R 28 + 3) ≔ R 0,
              CP (R 28 + 4) ≔ lg, CP (R 28 + 5) ≔ vars, R 28 ≔ R 28 + 6,
              gs ≔ c "push" [pc, gs]]),
            (op =? 8, [
              int "aop" (W pc), pc ≔ pc + 1,
              int "x" (c "walk" [c "inst" [pc, frame], 0]), int "y" (c "walk" [c "inst" [pc, frame], 0]),
              int "z" (c "inst" [pc, frame]), int "r" (c "arith" [aop, x, y]),
              iff (r =? 0) [bt ≔ 1] [int "ok" (c "unify" [z, r, v "s0"]), when (okv =? 0) [bt ≔ 1]]]),
            (op =? 9, [
              int "l" (c "alloc" [4]), H l ≔ W pc, H (l + 1) ≔ W (pc + 1), pc ≔ pc + 2, int "n" (H (l + 1)),
              int "terms" (c "alloc" [n + 1]), H (l + 2) ≔ terms, int "i" 0,
              loop (i <? n &&? ok0) [int "tt" (c "inst" [pc, frame]), H (terms + i) ≔ tt, i ≔ i + 1],
              H (l + 3) ≔ lg, lg ≔ l]),
            (op =? 10, [
              int "bb" (c "alloc" [3]), H bb ≔ W pc, pc ≔ pc + 1, int "tt" (c "inst" [pc, frame]),
              H (bb + 1) ≔ c "walk" [tt, 0], H (bb + 2) ≔ vars, vars ≔ bb]),
            (op =? 11, [
              int "i" (W pc), pc ≔ pc + 1, int "tt" (c "inst" [pc, frame]), int "bb" vars,
              loop (bb !=? 0 &&? H bb !=? i) [bb ≔ H (bb + 2)],
              int "x" NILT, when (bb !=? 0) [x ≔ H (bb + 1)],
              int "ok" (c "unify" [tt, x, v "s0"]), when (okv =? 0) [bt ≔ 1]])]
            [die 3, ret 0]]]],
    R 25 ≔ gs, R 26 ≔ lg, R 27 ≔ vars,
    ret 0]

def mainF (_ : Unit) : SlangFunctionDecl :=
  let s := v "s"; let k := v "k"; let go := v "go"; let r := v "r"; let i := v "i"; let st := v "st"
  let q := v "q"; let sub := v "sub"
  { attrs := [.shaderCompute, .numthreads 1 1 1], name := "main"
    params := [{ name := "tid", type := .vec .uint 3, semantic := .svDispatchThreadId }]
    body := [
      int "cmd" (R 7),
      cond [
        (v "cmd" =? 1, [
          R 0 ≔ R 8, R 1 ≔ 0, R 2 ≔ 200000000, R 24 ≔ 0, R 3 ≔ 0, R 4 ≔ 0, R 5 ≔ 0, R 6 ≔ 0, int "i" 0,
          loop (i <? 64) [H i ≔ 0, i ≔ i + 1], H NILT ≔ TN, H SNIL ≔ sNIL, H 40 ≔ 1,
          R 34 ≔ c "alloc" [W 3 + 1], i ≔ 0,
          loop (i <? W 3 &&? ok0) [int "kt" (c "konst_new" [i]), H (R 34 + i) ≔ v "kt", i ≔ i + 1],
          int "st" (c "alloc" [4]), H st ≔ 40, H (st + 1) ≔ 0, H (st + 2) ≔ 0, H (st + 3) ≔ 0, R 12 ≔ st]),
        (v "cmd" =? 5, [run (c "reroot" [R 8])]),
        (v "cmd" =? 6, [
          -- depth-first mode: relation 0's frame, its body as the only goal
          R 24 ≔ 1, R 28 ≔ 0, R 29 ≔ 0, R 26 ≔ 0, R 27 ≔ 0,
          int "ns" (W (5 + 1)), int "f" (c "alloc" [v "ns" + 1]), int "i" 0,
          loop (i <? v "ns" &&? ok0) [int "tv" (c "mk" [TV]), H (v "tv" + 1) ≔ i, H (v "f" + i) ≔ v "tv", i ≔ i + 1],
          R 30 ≔ v "f", R 25 ≔ c "push" [W (5 + 2), 0], run (c "dfs" [0])]),
        (v "cmd" =? 7, [run (c "dfs" [1])]),
        (v "cmd" =? 2, [
          int "q" (c "sn" [sCALL]), H (q + 4) ≔ R 8, H (q + 5) ≔ R 9, H (q + 1) ≔ R 10, R 13 ≔ c "imm" [q]]),
        (v "cmd" =? 3, [
          int "s" (R 13), R 11 ≔ 0, int "go" 1,
          loop (go =? 1 &&? ok0) [
            s ≔ c "whnf" [s], int "k" (H s),
            cond [
              (k =? sNIL, [go ≔ 0]),
              (k =? sIMM, [s ≔ H (s + 2)]),
              (k =? sWAIT, [int "r" (c "wait_resume" [s]), iff (r =? 0) [go ≔ 0] [s ≔ r]])]
              [R 12 ≔ H (s + 1), R 13 ≔ H (s + 2), R 11 ≔ 1, go ≔ 0]]])]
        [int "sub" (R 10), R 11 ≔ c "unify" [R 8, R 9, sub], R 10 ≔ sub]] }

def bnd (k : Nat) (name : String) : SlangBinding :=
  { name, type := .rwBuf I, binding := some k, space := some 0 }

def searchModule : SlangShaderModule :=
  { globals := ["W", "H", "R", "S", "C", "EV", "K", "KV", "MP", "OC", "B", "RS", "CP", "TR"].zipIdx.map fun (n, k) => bnd k n
    functions := [dieF, allocF, mkF, ld64F, st64F, ldfF, stfF, rerootF, walkF, extF, occursF, unifyF, konstF, konstSharedF, instF, skipTermF,
      skipGoalF, snF, cpF, unitF, mplusF, bindF, immF, dupStateF, withSubF, kputF, keyTermF, keyArgsF, keyEqF,
      keyCopyF, copyTermF, tableFindF, wait1F, waitResumeF, waitMergeF, waitMapF, arithF, evalF, whnfF, pushF, dfsF, mainF ()] }

end KanrenSlang.Search
