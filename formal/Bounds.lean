import Std
namespace A008782

theorem jumpSix (a b c d e x y z w p q r : Int)
    (h : x=a+b) (i : y=b+c) (j : z=c+d) (k : w=d+e)
    (l : q-p=b-a) (m : r-q=e-d) :
    r-p = -x+2*y-2*z+w ∧
    ((r-p).natAbs : Int) ≤ (x.natAbs : Int)+2*y.natAbs+2*z.natAbs+w.natAbs := by
  omega

theorem variation (n h Z V : Int) (span : 2*(n-h) ≤ V)
    (triangle : V ≤ 6*Z) : n-h ≤ 3*Z := by omega

-- u,v are successive doubled deviations. d and z are their half difference and half sum.
def R (d z : Int) := d*d - 3*(d.natAbs : Int) + 2 + z*z - (z.natAbs : Int)

theorem localCost (u v d z : Int) (a : v-u = 2*d) (b : u+v = 2*z) :
    0 ≤ R d z ∧ 2 * (R d z + 3*(d.natAbs : Int) + (z.natAbs : Int) - 2) = u*u+v*v := by
  have square (x : Int) : x*x = (x.natAbs : Int)*(x.natAbs : Int) := by
    rcases Int.natAbs_eq x with h|h <;> grind
  have nonneg (x : Int) : 0 ≤ (x-1)*(x-2) := by
    by_cases h : x ≤ 1
    · exact Int.mul_nonneg_of_nonpos_of_nonpos (by omega) (by omega)
    · exact Int.mul_nonneg (by omega) (by omega)
  unfold R
  constructor
  · rw [square d, square z]
    have h := nonneg (d.natAbs : Int)
    have k := nonneg ((z.natAbs : Int)+1)
    grind
  · grind

theorem budget (C E n g h A Z T : Int)
    (account : T + 3*A + Z - 2*n = E)
    (jump : 2*(n-g) ≤ A) (twoJump : n-h ≤ 3*Z) (cap : E ≤ C) :
    3*T ≤ 3*(C-4*n+6*g)-n+h := by omega

theorem searchBound (C E n g A Z T : Int)
    (account : T + 3*A + Z - 2*n = E)
    (jump : 2*(n-g) ≤ A) (cap : E ≤ C) :
    T + Z ≤ C-4*n+6*g := by omega

theorem peak (p : Nat → Int) (n : Nat) :
    ∃ k ≤ n, ∀ j ≤ n, p j ≤ p k := by
  induction n with
  | zero => exact ⟨0, by omega, fun j hj => by rw [show j = 0 by omega]; omega⟩
  | succ n ih =>
    obtain ⟨k,hk,h⟩ := ih
    by_cases e : p k ≤ p (n+1)
    · refine ⟨n+1, by omega, ?_⟩
      intro j hj
      by_cases a : j = n+1
      · subst j; omega
      exact Int.le_trans (h j (by omega)) e
    · refine ⟨k, by omega, ?_⟩
      intro j hj
      by_cases a : j = n+1
      · subst j; omega
      exact h j (by omega)

-- p is the partial sum of n*(R + abs z) - B, extended by one period.
theorem rotation (p : Nat → Int) (n : Nat) (hn : 0 < n)
    (period : ∀ i ≤ n, p (n+i) ≤ p i) :
    ∃ k < n, ∀ j ≤ n, p (k+j) ≤ p k := by
  obtain ⟨k,hk,h⟩ := peak p (n-1)
  refine ⟨k, by omega, ?_⟩
  intro j hj
  by_cases a : k+j < n
  · exact h _ (by omega)
  have e := period (k+j-n) (by omega)
  rw [show n+(k+j-n) = k+j by omega] at e
  exact Int.le_trans e (h _ (by omega))

theorem unitLoss (a b s t w : Int) (balance : a=s+1) (other : b=t-1)
    (rest : 0 ≤ w) (ord : s ≥ t)
    (loss : a*a+b*b-s*s-t*t+w=2) : s=t ∧ a=b+2 ∧ w=0 := by
  have e : 2*s - 2*t + w = 0 := by grind
  omega

end A008782
#print axioms A008782.localCost
#print axioms A008782.budget
#print axioms A008782.peak
#print axioms A008782.rotation
#print axioms A008782.unitLoss
#print axioms A008782.jumpSix
#print axioms A008782.variation
#print axioms A008782.searchBound
