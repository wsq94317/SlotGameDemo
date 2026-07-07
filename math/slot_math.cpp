// RETRO QUEST -- slot math engine (C++)
// ======================================
// Computes the FULL game math:
//   (1) Base game by exact enumeration of all 22^3 = 10,648 paylines
//       -> RTP, hit frequency, EV/spin, win distribution
//   (1b) Near-miss rates (no win, a high symbol on exactly 2 of 3 payline cells)
//   (2) Bonus (multiplier double-wheel) analytically -> E[bonus], max, P(GRAND), bonus RTP
//   (3) Total RTP = base + bonus
//   (4) Full-session Monte-Carlo (line wins + star collection + bonus triggers)
//       -> realized TOTAL RTP, bonus frequency, longest line dry spell
//
// Build (MSVC):  cl /EHsc /O2 /std:c++17 /nologo slot_math.cpp
// Build (g++) :  g++ -O2 -std=c++17 slot_math.cpp -o slot_math
//
// Note: payouts are in units of "x bet". BET=1 so payout multiples == payout amounts.
// (Game bet is $1, denomination $1 => the x-figure IS the dollar amount.)

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <random>
#include <iomanip>
#include <initializer_list>
using namespace std;

static const string WILD = "WILD";
static const double BET  = 1.0;

// Expand a {symbol,count} list into a 22-stop reel strip.
vector<string> buildReel(const vector<pair<string,int>>& counts) {
    vector<string> strip;
    for (const auto& kv : counts)
        for (int n = 0; n < kv.second; ++n) strip.push_back(kv.first);
    if ((int)strip.size() != 22) { cerr << "Reel size " << strip.size() << " != 22\n"; exit(1); }
    return strip;
}

// Payline rule: 3-of-a-kind only; WILD substitutes; 3 WILDs pay as the WILD (=Crown) value;
// STAR/BLANK are not in the paytable -> pay 0.
double evalLine(const string& a, const string& b, const string& c, const map<string,double>& pay) {
    vector<string> nw;
    if (a != WILD) nw.push_back(a);
    if (b != WILD) nw.push_back(b);
    if (c != WILD) nw.push_back(c);
    if (nw.empty()) return pay.at(WILD);                 // three wilds
    for (size_t i = 1; i < nw.size(); ++i) if (nw[i] != nw[0]) return 0.0;  // mixed -> no win
    auto it = pay.find(nw[0]);
    return (it == pay.end()) ? 0.0 : it->second;         // same symbol (wilds filled in)
}

int main() {
    // ---------- Design (locked) ----------
    vector<pair<string,int>> r1 = {{"CROWN",2},{"BOX",2},{"POTION",4},{"BAG",7},{WILD,2},{"STAR",5},{"BLANK",0}};
    vector<pair<string,int>> r2 = {{"CROWN",2},{"BOX",2},{"POTION",4},{"BAG",7},{WILD,2},{"STAR",4},{"BLANK",1}};
    vector<pair<string,int>> r3 = {{"CROWN",1},{"BOX",2},{"POTION",4},{"BAG",6},{WILD,2},{"STAR",2},{"BLANK",5}};
    vector<vector<string>> reels = { buildReel(r1), buildReel(r2), buildReel(r3) };
    map<string,double> pay = {{"CROWN",40},{"BOX",15},{"POTION",10},{"BAG",3},{WILD,40}};

    cout << fixed << setprecision(4);

    // ---------- (1) Base game: exact enumeration ----------
    long long total = 0, hit = 0; double totalPay = 0; map<double,long long> dist;
    for (const auto& a : reels[0])
        for (const auto& b : reels[1])
            for (const auto& c : reels[2]) {
                double p = evalLine(a, b, c, pay);
                ++total; totalPay += p; ++dist[p]; if (p > 0) ++hit;
            }
    double rtpBase = totalPay / total / BET;
    double hitFreq = (double)hit / total;
    double evNet   = totalPay / total - BET;

    cout << "=== (1) BASE GAME -- exact enumeration of 22^3 = " << total << " lines ===\n";
    cout << "Base RTP        : " << rtpBase * 100 << "%\n";
    cout << "Hit frequency   : " << hitFreq * 100 << "%  (about 1 win in " << 1.0 / hitFreq << " spins)\n";
    cout << "EV per spin     : " << evNet << " (house edge " << -evNet / BET * 100 << "%)\n";
    cout << "Win distribution (3-of-a-kind only):\n";
    for (const auto& kv : dist) {
        if (kv.first == 0) continue;
        double pr = (double)kv.second / total;
        cout << "   pay " << setw(4) << (int)kv.first << "x : " << setw(4) << kv.second
             << " combos , P=" << pr * 100 << "% , RTP contrib " << kv.first * kv.second / total * 100 << "%\n";
    }

    // ---------- (1b) Near-miss analysis (exact enumeration) ----------
    // "So close": no win, and a high symbol (Crown, else Box) lands on exactly 2 of the 3
    // payline cells (a WILD counts toward it). Matches the prototype's near-miss highlight.
    auto count2 = [](const string& a, const string& b, const string& c, const string& t) {
        int k = 0; if (a == t || a == WILD) ++k; if (b == t || b == WILD) ++k; if (c == t || c == WILD) ++k; return k;
    };
    long long nmCrown = 0, nmBox = 0, nmDram = 0;
    for (const auto& a : reels[0])
        for (const auto& b : reels[1])
            for (const auto& c : reels[2]) {
                if (evalLine(a, b, c, pay) > 0) continue;       // a real win is not a near-miss
                if (count2(a, b, c, "CROWN") == 2) ++nmCrown;
                else if (count2(a, b, c, "BOX") == 2) ++nmBox;
                if (a == "CROWN" && b == "CROWN" && c != "CROWN" && c != WILD) ++nmDram;  // engineered dramatic case
            }
    cout << "\n=== (1b) NEAR-MISS (no win, high symbol on exactly 2 of 3 cells, wild counts) ===\n";
    cout << "Crown near-miss : " << nmCrown << " (" << 100.0 * nmCrown / total << "%)\n";
    cout << "Box near-miss   : " << nmBox << " (" << 100.0 * nmBox / total << "%)\n";
    cout << "Combined        : " << (nmCrown + nmBox) << " (" << 100.0 * (nmCrown + nmBox) / total << "% of all spins)\n";
    cout << "  engineered Crown-Crown-watch-reel-3 sub-case: " << nmDram
         << " (" << 100.0 * nmDram / total << "%, ~4x the symmetric baseline)\n";

    // ---------- (2) Bonus: multiplier double-wheel (analytic) ----------
    vector<double> aV = {10,20,50,100}, aP = {.90,.05,.03,.02};   // prize wheel (raised floor)
    vector<double> bV = {1,2,5,10},     bP = {.50,.30,.15,.05};   // multiplier wheel
    double EA = 0, EB = 0;
    for (size_t i = 0; i < aV.size(); ++i) EA += aV[i] * aP[i];
    for (size_t i = 0; i < bV.size(); ++i) EB += bV[i] * bP[i];
    double Ebonus = EA * EB;                       // independence -> E[A*B]=E[A]*E[B]
    double maxWin = aV.back() * bV.back();
    double pGrand = aP.back() * bP.back();
    int totalStars = 11, N = 180;
    double mu    = 3.0 * totalStars / 22.0;        // expected stars collected per spin (3x3, linearity)
    double efill = N / mu;                          // expected spins to fill meter
    double rtpBonus = Ebonus / efill;               // renewal-reward: payout per spin from bonus

    cout << "\n=== (2) BONUS -- multiplier double-wheel (payout = A x B) ===\n";
    cout << "E[A]=" << EA << "  E[B]=" << EB << "  E[bonus]=E[A]*E[B]=" << Ebonus << "x\n";
    cout << "Max win=" << maxWin << "x   P(GRAND)=" << pGrand << " = 1/" << (long long)(1.0 / pGrand + 0.5) << " bonuses\n";
    cout << "Meter: stars=" << totalStars << ", N=" << N << ", mu=" << mu
         << " stars/spin, E[fill]=" << efill << " spins (~1/" << efill << " trigger)\n";
    cout << "Bonus RTP = E[bonus]/E[fill] = " << rtpBonus * 100 << "%\n";

    // ---------- (3) Total ----------
    cout << "\n=== (3) TOTAL RTP = base + bonus = " << rtpBase * 100 << "% + "
         << rtpBonus * 100 << "% = " << (rtpBase + rtpBonus) * 100 << "%  (target 90%) ===\n";

    // ---------- (4) Full-session Monte-Carlo (line + collection + bonus) ----------
    auto spinWheel = [](const vector<double>& V, const vector<double>& P,
                        mt19937& rng, uniform_real_distribution<double>& U) -> double {
        double r = U(rng), c = 0;
        for (size_t i = 0; i < V.size(); ++i) { c += P[i]; if (r < c) return V[i]; }
        return V.back();
    };

    cout << "\n=== (4) MONTE-CARLO (line + star collection + bonus) ===\n";
    for (long long spins : {1000LL, 1000000LL}) {
        mt19937 rng(42);
        uniform_int_distribution<int> stop(0, 21);
        uniform_real_distribution<double> U(0.0, 1.0);
        double tPay = 0, bonusPay = 0; long long meter = 0, bonusCnt = 0; int dry = 0, longest = 0;
        for (long long s = 0; s < spins; ++s) {
            int js[3] = { stop(rng), stop(rng), stop(rng) };
            double lp = evalLine(reels[0][js[0]], reels[1][js[1]], reels[2][js[2]], pay);
            tPay += lp;
            // count stars in each reel's 3-cell window (cyclic): payline +- 1
            int st = 0;
            for (int rI = 0; rI < 3; ++rI)
                for (int d = -1; d <= 1; ++d) {
                    int idx = ((js[rI] + d) % 22 + 22) % 22;
                    if (reels[rI][idx] == "STAR") ++st;
                }
            meter += st;
            if (meter >= N) {
                double A = spinWheel(aV, aP, rng, U), B = spinWheel(bV, bP, rng, U);
                double bp = A * B; tPay += bp; bonusPay += bp; ++bonusCnt; meter -= N;
            }
            if (lp < BET) { ++dry; if (dry > longest) longest = dry; } else dry = 0;
        }
        double realized = tPay / spins / BET;
        cout << "  " << setw(9) << spins << " spins: realized TOTAL RTP=" << realized * 100
             << "% , bonuses=" << bonusCnt << " (1/" << (bonusCnt ? (double)spins / bonusCnt : 0.0)
             << ") , longest line dry spell=" << longest << " spins\n";
    }

    cout << "\nPress Enter to exit...";
    cin.get();        // keep the console window open when double-clicked (Windows)
    return 0;
}
