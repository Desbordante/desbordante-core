
# Basic

These scenarios showcase a single pattern by discussing its definition and providing a brief introduction through simple examples. Furthermore, they briefly describe how to use it — how to discover or validate it in Python code. It's usually a good idea to first skim through the corresponding paper, which is listed in the main readme file.

## Discovery
+ [data_stats.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/data_stats.py) — a scenario showing how to compute simple statistics (e.g. min, max over a column, etc) over a table with Desbordante.
+ [mining_ac.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_ac.py) — a scenario showing the discovery of algebraic constraints.
+ [mining_adc.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_adc.py) — a scenario showing how to discover approximate denial constraints.
+ [mining_afd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_afd.py) — a scenario showing how to discover approximate functional dependencies.
+ [mining_aind.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_aind.py) — a scenario showing how to discover approximate inclusion dependencies.
+ [mining_ar.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_ar.py) — a scenario showing how to discover association rules.
+ [mining_aucc.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_aucc.py) — a scenario showing how to discover approximate unique column combinations.
+ [mining_cfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_cfd.py) — a scenario showing how to discover conditional functional dependencies.
+ [mining_dd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_dd.py) — a scenario showing how to discover differential dependencies.
+ [mining_fem](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_fem) — scenarios showing how to discover frequent episodes (all, maximal, and top-k) in a sequence of events.
+ [mining_fd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_fd.py) — a scenario showing how to discover exact functional dependencies.
+ [mining_fd_approximate.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_fd_approximate.py) — a scenario showing how to discover exact functional dependencies using an approximate algorithm.
+ [mining_ga_rfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_ga_rfd.py) — a scenario showing how to discover relaxed functional dependencies and detect errors using the GA-RFD algorithm.
+ [mining_gfd](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_gfd) — scenarios showing how to discover graph functional dependencies.
+ [mining_ind.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_ind.py) — a scenario showing how to discover inclusion dependencies.
+ [mining_list_od.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_list_od.py) — a scenario showing how to discover order dependencies based on list axiomatization.
+ [mining_md.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_md.py) — a scenario showing how to discover matching dependencies.
+ [mining_nar.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_nar.py) — a scenario showing how to discover numerical association rules.
+ [mining_pfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_pfd.py) — a scenario showing how to discover probabilistic functional dependencies.
+ [mining_set_od_1.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_set_od_1.py) — a scenario showing how to discover order dependencies based on set axiomatization, part 1.
+ [mining_set_od_2.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_set_od_2.py) — a scenario showing how to discover order dependencies based on set axiomatization, part 2.
+ [mining_sfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_sfd.py) — a scenario showing how to discover soft functional dependencies.
+ [mining_ucc.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/mining_ucc.py) — a scenario showing how to discover exact unique column combinations.

## Verification
+ [verifying_ar.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_ar.py) — a scenario showing how to verify an association rules.
+ [verifying_aucc.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_aucc.py) — a scenario showing how to verify an approximate unique column combination.
+ [verifying_cfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_cfd.py) — a scenario showing how to verify a conditional functional dependency.
+ [verifying_dc.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_dc.py) — a scenario showing how to verify a denial constraint.
+ [verifying_dd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_dd.py) — a scenario showing how to verify a differential dependency.
+ [verifying_fd_afd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_fd_afd.py) — a scenario showing how to verify exact and approximate functional dependencies.
+ [verifying_gdd](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_gdd) — a scenario showing how to verify a graph differential dependency.
+ [verifying_gfd](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_gfd) — a scenario showing how to verify a graph functional dependency.
+ [verifying_ind_aind.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_ind_aind.py) — a scenario showing how to verify an approximate and exact inclusion dependencies.
+ [verifying_md.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_md.py) — a scenario showing how to verify a matching dependency.
+ [verifying_nd](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_nd) — a scenario showing how to verify a numerical dependency.
+ [verifying_mfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_mfd.py) — a scenario showing how to verify metric functional dependencies.
+ [verifying_pac](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_pac) — scenarios showing how to verify different kinds of probabilistic approximate constraints.
+ [verifying_pfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_pfd.py) — a scenario showing how to verify probabilistic functional dependency.
+ [verifying_rfd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_rfd.py) — a scenario showing how to verify a relaxed functional dependency.
+ [verifying_ucc.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/verifying_ucc.py) — a scenario showing how to verify a unique column combination.

## Dynamic verification
+ [dynamic_verifying_afd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/dynamic_verifying_afd.py) — a scenario showing how to verify an approximate functional dependency in a dynamic setting.
+ [dynamic_verifying_fd.py](https://github.com/Desbordante/desbordante-core/tree/main/examples/basic/dynamic_verifying_fd.py) — a scenario showing how to verify a functional dependency in a dynamic setting.
