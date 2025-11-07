#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <kitty/kitty.hpp>
#include "utils.h"
#include "decomp.h"
#include "format.h"
#include "opt_rops.h"


inline void add_new_erops(const uint64_t& pi_nr, const std::vector<vertex>& new_rops, const std::vector<uint64_t>& erop_map)
{
    for (uint64_t rop_nr = 0; rop_nr < new_rops.size(); ++rop_nr)
    {
        const auto& rop = new_rops[rop_nr];
        const bool in_inv = rop_nr == 0? false : new_rops[rop.head].cfs[rop.head_finr].is_inverted;
        const auto& erop_cover = rops_type ? cover_CNOR(rop.tails, in_inv) : (rop_nr == rop.head? cover_NOR(rop.tails, true) : cover_NOR(rop.tails, !in_inv));
        erop new_erop = {pi_nr, erop_map[rop_nr], in_inv? ~erop_cover : erop_cover};
        existing_rops.push_back(new_erop);
    }
}


inline void de_normalize_erops(const TT& target)
{
    for (auto& rop : existing_rops)
    {
        rop.cover = ~(rop.cover ^ target);
    }
}


inline void add_new_eLegs(const std::vector<vertex>& new_rops, const Leg &sLeg)
{
    if (!is_const0(sLeg.cover)){
        if (!sLeg.isRop && !sLeg.isERop) {
            bool Leg_exists = false;
            for (const auto& eL : eLegs) {
                if (eL.cover == sLeg.cover) {
                    Leg_exists = true;
                    break;
                }
            }
            if (!Leg_exists) {
                eLegs.push_back(sLeg);
            }
        }
    }
    for (const auto& r : new_rops)
    {
        for (auto t_nr = 0; t_nr < r.tails.size(); ++t_nr) {
            auto& t = r.tails[t_nr];
            const auto tcover = r.cfs[t_nr].is_inverted? ~t.cover : t.cover;
            if (!sLeg.isRop && !sLeg.isERop) {
                bool Leg_exists = false;
                for (const auto& eL : eLegs) {
                    if (eL.cover == tcover) {
                        Leg_exists = true;
                        break;
                    }
                }
                if (!Leg_exists) {
                    eLegs.push_back(t);
                    // todo: check if this works
                    if (r.cfs[t_nr].is_inverted) {
                        eLegs.back().cover = tcover;
                    }
                }
            }
        }
    }
}


inline void de_normalize_eLegs(const TT& target) {
    for (auto& l : eLegs) {
        l.cover = ~(l.cover ^ target);
    }
}

// map to Rop LUT
// todo: test how much slower dynamic tts are
//decomp: gets: TT. gives: bench string, no.rops, TT?, todo: judge how to incorporate rops back into luts, mark surviving LUTs?
//todo: only replace if len(rops) == 0, so only Leg decomp. First round: try to replace as much rop-luts with Leg luts, mffc.
// second round: allow larger cones, apply cut based rewriting?

/*void optimize(mockturtle::mig_network& ntk)
{
    for (auto i = 0; i <3; ++i) {
        /*mockturtle::refactoring(ntk);
    shannon_resynthesis<mig_network> shresyn;
      refactoring_params rfps;
      //rfps.allow_zero_gain = true;
      //rfps.use_dont_cares = true;
      depth_view mig_depth{mig_refactor};
      fanout_view mig_view{mig_depth};
      refactoring( mig_refactor, shresyn, rfps ); // todo: works with shannon
      mig_refactor = cleanup_dangling( mig_refactor );*/
        //mockturtle::resubstitution(ntk);
        /*using resub_view_t = mockturtle::fanout_view<mockturtle::depth_view<mockturtle::mig_network>>;
        mockturtle::depth_view<mockturtle::mig_network> depth_view{ntk};
        resub_view_t resub_view{depth_view};
        mockturtle::resubstitution_params ps;
        mig_resubstitution( resub_view, ps );

        mockturtle::balancing(ntk);
        mockturtle::algebraic_depth_rewriting(ntk);
        mockturtle::cut_rewriting(ntk);
        mockturtle::cleanup_dangling(ntk);*/
/*    }
}*/

void test_complete() {
    // read_in (somehow) aig
    // optimize
    // (would be nice to map to NOR/CNOR first)
    // create mffcs for each vertex, make priority list
    // run decomp
    // replace with best combination

}


uint64_t count_legs(const multi_pos& mpo, const bool post_opt) {
    if (post_opt) return mpo.sLegs.size();
    uint64_t legs = mpo.sLegs.size();
    for (const auto& r: mpo.rops) {
        for (const auto& t : r.tails) {
            if (!t.isRop && !t.isERop) {
                legs ++;
            }
        }
    }
    return legs;
}


constexpr std::array<std::pair<int, std::string_view>, 11> tt_targets = {{
    {0, "target6_m6"},
    {1, "target7_ctrl"},
    {2, "target8_gf4"},
    {3, "target8_m8"},
    {4, "target10_23"},
    {5, "target11_int2float"},
    {6, "mapped_block_tt16"},
    {7, "Ein_top_AE_tt18"},
    {8, "mul1_tt20"},
    {9, "AB_XXX_tt14"},
    {10, "t10_cavlc"}
}};
//constexpr std::string_view TT_TARGET = !use_external_target? tt_targets[0].second : @TT_TARGET@;


// todo: dont use ERop-Legs when creating new R-ops and the inversion changes -> NOR or CNOR-leg > 0
int main(int argc, char* argv[])
{
    // todo: dont re-use Legs
    // todo: when distributing care-bits: try to keep the ones already assigned

    // todo: check if ref in while (cover_advance & !full_cover) messed something up -> t15_gary

    // todo: t16_ex7: memory leak


    //decomp_10_r: /home/fxb/CLionProjects/decomp_linux/decomp.cpp:725: std::pair<std::vector<vertex>, Leg> decompose(const TT&): Assertion `cl == new_Leg.cover' failed.
    // todo: t14_misex ? decomp_14_r: /home/fxb/CLionProjects/decomp_linux/decomp.cpp:725: std::pair<std::vector<vertex>, Leg> decompose(const TT&): Assertion `cl == new_Leg.cover' failed.

    // todo: t16_pm1 fails the optimization
    // todo: t14_table3 stuck on leg optimisation
    // todo: t8_b7, t9_newxcpla1 does not optimize
    // todo: t9_prom1 loop stuck when using advance +4

    // todo: t8_b11 optimize failed AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA
    // todo: one of the 11s on the server: double free or corruption (out) return code -6
    // t9_max46 -> min 10 R-ops

    std::cout << "remove pi/pair opt restriction <- needs different handling of Legs" << std::endl;
    //tt_target = read_in_tt("./tts/", tt_target + ".txt");


    /*NT_TIB* tib = (NT_TIB*)NtCurrentTeb();
    void* stack_base = tib->StackBase;
    void* stack_limit = tib->StackLimit;
    std::cout << "Stack size: " << ((char*)stack_base - (char*)stack_limit) / 1024 << " KB\n";
    return 0;*/
    //aig2tt();
    //return 0;
    // todo: remove rop husks from cached if position is fully covered
    std::string tt_target = "t7_5xp1"; //"t14_misex3c"//"t14_alu4"//"t24_ttt2"//"t9_prom1";//"mapped_block_tt16";//"t19_shift";//"t9_max46";//"target6_m6";
    num_vars = 7;   //3455, 141602  t10ex1010 slightly worse rn
    const uint64_t scost = num_vars > 12? 4 : 3 /*+ num_vars/2*/;   //223      2:12
    uint64_t nr_legs = 0;
    uint64_t longest_leg = 0;
    std::string folder_tts = "../tts";
    std::string folder_scrtch = "../scrtch";
    if (!std::filesystem::exists(folder_scrtch)) {
        if (!std::filesystem::create_directory(folder_scrtch)) {
            std::cerr << "Error creating directory " << folder_scrtch << std::endl;
        }
    }

    if (argc > 1) {
        num_vars = std::stoull(argv[1]);
        if (argc > 2) {
            tt_target = argv[2];
            if (argc > 3) {
                folder_tts += "/benchmarks";
                folder_scrtch += "/benchmarks";

                if (!std::filesystem::exists(folder_scrtch)) {
                    if (!std::filesystem::create_directory(folder_scrtch)) {
                        std::cerr << "Error creating directory " << folder_scrtch << std::endl;
                    }
                }
            }
        }
    }
    std::cout << "target: " << tt_target << std::endl;
    std::vector<std::pair<std::string, std::vector<TT>>> file_targets;
    const bool benchmarks = false;
    if (benchmarks) {
        // collect all strings to open
        for (const auto& tt_entry: std::filesystem::directory_iterator(std::string(folder_tts))) {
            if (!tt_entry.is_regular_file()) continue;
            std::string filename = tt_entry.path().filename().string();
            file_targets.emplace_back(filename.substr(0, filename.size() - 4), read_in_tt(std::string(folder_tts) + "/" + filename));
        }
    }
    else {
         file_targets.emplace_back(std::pair{"", read_in_tt(folder_tts + "/" + std::string{tt_target} + ".txt")});
    }
    const std::string result_folder = folder_scrtch + "/" + std::string(tt_target);
    if (!std::filesystem::exists(result_folder)) {
        if (!std::filesystem::create_directory(result_folder)) {
            std::cerr << "Error creating directory " << result_folder << std::endl;
        }
    }


    // todo: do this in seperate function
    for (const auto& [tt_name, tt_targets] : file_targets) {
        std::string decomp_info = "nr_pis: " + std::to_string(num_vars) + "\nnr_pos: " + std::to_string(tt_targets.size()) + "\n";
        uint64_t nr_rops = 0;
        uint64_t nr_vops = 0;
        for (uint64_t s_nr = 0; s_nr < tt_targets.size(); ++s_nr)
        {
            //continue;
            //if (s_nr != 11) continue;
            // todo: handle 0 rops result single Leg, single literal
            std::cout << std::endl;
            std::cout << "po_nr: " << s_nr << std::endl;
            const auto& target = tt_targets[s_nr];
            std::cout << target.num_bits() << std::endl;
            printCurrentTimestamp();

            de_normalize_erops(target);

            auto start_po = std::chrono::high_resolution_clock::now();
            auto [new_rops, sLeg] = decompose(target, scost);
            auto end_po = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration_po = end_po - start_po;
            printCurrentTimestamp();
            nr_rops += new_rops.size();
            if (new_rops.empty()) {
                nr_vops += sLeg.vop_nrs.size();
                nr_legs ++;
            }
            else {
                for (const auto& rop : new_rops)
                {
                    for (const auto& L : rop.tails) {
                        if (L.isERop && !L.vop_nrs.empty()) {
                            std::cout << "use of erop at Leg-end: " << L.lnr << std::endl;
                        };
                        if (L.isRop || L.isERop) continue;
                        nr_vops += L.vop_nrs.size();
                        nr_legs ++;
                        longest_leg = std::max(longest_leg, L.vop_nrs.size());
                    }
                }
            }
            decomp_info += "po: " + std::to_string(s_nr) + "\n" + std::to_string(duration_po.count()) + " ms\nRops: " + std::to_string(new_rops.size()) + "\n";
            auto [bench_string, new_erop_map] = create_bench_string_cnor(new_rops, sLeg);
            std::ofstream boutfile(result_folder + "/" + std::string{filebase} + tt_name + "_" + std::to_string(s_nr) + ".bench");
            if (!boutfile) {
                std::cerr << "Error opening file for writing.\n";
                return 1;
            }
            boutfile << bench_string;
            boutfile.close();

            if (reuse_rops) add_new_erops(s_nr, new_rops, new_erop_map);

            /*if (existing_rops.size() >= 48) {
                std::cout << to_binary(existing_rops[47].cover) << std::endl;
            }*/
            de_normalize_erops(target);

            decomp_info += "Leg count: " + std::to_string(nr_legs) + "\n";
            decomp_info += "longest leg: " + std::to_string(longest_leg) + "\n";
            std::ofstream foutfile(result_folder + "/decomp_info" + std::string(REUSE_ROPS? "_r" : "") + "_f.txt");
            if (!foutfile) {
                std::cerr << "Error opening file for writing.\n";
                return 1;
            }
            foutfile << decomp_info;
            foutfile.close();
        }
        std::cout << "total rops count: " << nr_rops << std::endl;
        std::cout << "vops count: " << nr_vops << "\n" << std::endl;
        std::cout << "Leg count: " << nr_legs << "\n" << std::endl;
        std::cout << "longest leg: " << longest_leg << "\n" << std::endl;

        auto file_target = read_in_tt(folder_tts + "/" + std::string{tt_target} + ".txt");
        multi_pos mo = readin_files_from_folder(folder_scrtch + "/" + std::string{tt_target});
        for (auto po_nr = 0; po_nr < file_target.size(); ++po_nr) {
            // todo: do this in the readin function?
            if (file_target[po_nr] != mo.otts[po_nr]) {
                std::cout << po_nr << std::endl;
                std::cout << to_binary(file_target[po_nr]) << std::endl;
                std::cout << to_binary(mo.otts[po_nr]) << std::endl;
                const auto& r = mo.rops[mo.pos[po_nr].second];
                std::cout << to_binary(r.tails[0].cover & ~(~r.tails[1].cover | r.tails[2].cover)) << std::endl;
                std::cout << to_binary(r.tails[0].cover & ~(r.tails[1].cover | ~r.tails[2].cover)) << std::endl;
                std::cout << to_binary(r.tails[0].cover & ~(~r.tails[1].cover | ~r.tails[2].cover)) << std::endl;
                std::cout << to_binary(r.tails[0].cover) << "\n" << to_binary(r.tails[1].cover) << "\n" << to_binary(r.tails[2].cover) << std::endl;
                throw std::runtime_error("readin output wrong");
            }
        }
        std::cout << "rops before: " << mo.rops.size() << std::endl;
        std::cout << "Legs before: " << mo.sLegs.size() << std::endl;
        decomp_info += "before opt:\nR-ops: " + std::to_string(mo.rops.size()) + "\nLegs: " + std::to_string(mo.sLegs.size()) + "\n";
        nr_vops = 0;
        for (const auto sL : mo.sLegs) {
            nr_vops += sL.vop_nrs.size();
            max_Leg_length = std::max(max_Leg_length, sL.vop_nrs.size());
        }
        std::cout << "vops count: " << nr_vops << "\n" << std::endl;
        decomp_info += "max_Leg_length: " + std::to_string(max_Leg_length) + "\n";
        //std::cout << decomp_info << std::endl;
        //sameBE(mo);
        std::ofstream b4optoutfile(result_folder + "/decomp_info" + std::string(REUSE_ROPS? "_r" : "") + "_f.txt");
        if (!b4optoutfile) {
            std::cerr << "Error opening file for writing.\n";
            return 1;
        }
        b4optoutfile << decomp_info;
        b4optoutfile.close();
        if (opt) {
            mo = optimize_rops(mo);
            std::cout << "rops after: " << mo.rops.size() << std::endl;
            std::cout << "legs after: " << mo.sLegs.size() << std::endl;
            decomp_info += "after opt:\nR-ops: " + std::to_string(mo.rops.size()) + "\nLegs: " + std::to_string(mo.sLegs.size()) + "\n";
        }
        std::ofstream outfile(result_folder + "/decomp_info" + std::string(REUSE_ROPS? "_r" : "") + ".txt");
        if (!outfile) {
            std::cerr << "Error opening file for writing.\n";
            return 1;
        }
        outfile << decomp_info;
        outfile.close();
        std::filesystem::remove(result_folder + "/decomp_info" + std::string(REUSE_ROPS? "_r_f.txt" : "_f.txt"));
    }
    std::cout << "max_Leg_length: " << max_Leg_length << std::endl;
    return 0;
}

// todo: │ prep:...aaaaaaa.....decomp_r: /scratch/local1/bayhurfx2/decomp_linux18er/decomp.cpp:357: std::set<std::pair<long unsig │
// int, long unsigned int> > prep4expansion(std::vector<┌───────────┐sertion `!to_visit.empty()' failed.                  │
// stdout: None                                         │ 0:python3 │                                                     │
// stderr: None
// todo: 1010 stuck