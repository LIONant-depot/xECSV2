#include "xecs.h"
#include <cstdio>
#include <vector>
#include <crtdbg.h>

//------------------------------------------------------------------------------------------------
// findEntity with optional components (pointer arguments): every entity gets its OWN component, whatever its row in the pool, and null when it has none.
// The rows after the first used to be reached by the size of a pointer instead of the component's, so all but the first entity of a pool read (and wrote) somewhere
// inside the first ones.
//
//      cl /std:c++latest /EHsc /Od /MDd (the include paths of any other test here) smoke_test_optional.cpp
//------------------------------------------------------------------------------------------------

struct place { constexpr static auto typedef_v = xecs::component::type::data{ .m_pName = "OptPlace" }; int m_Id = 0; };
struct big   { constexpr static auto typedef_v = xecs::component::type::data{ .m_pName = "OptBig"   }; int m_Id = 0; int m_Pad[23]{}; };
struct tiny  { constexpr static auto typedef_v = xecs::component::type::data{ .m_pName = "OptSmall" }; short m_Id = 0; };

struct idle : xecs::system::instance { constexpr static auto typedef_v = xecs::system::type::update{ .m_pName = "OptIdle" }; void operator()(place&) const noexcept {} };

int main()
{
    // (nothing waits in a window for somebody to press a button)
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT); setvbuf(stdout, nullptr, _IONBF, 0);
    for (int Kind : { _CRT_ASSERT, _CRT_ERROR }) { _CrtSetReportMode(Kind, _CRTDBG_MODE_FILE); _CrtSetReportFile(Kind, _CRTDBG_FILE_STDERR); }
    xecs::game_mgr::instance GameMgr; GameMgr.RegisterComponents<place, big, tiny>(); GameMgr.RegisterSystems<idle>();     // (the first system fixes the components' numbers)
    constexpr int N = 9; int Bad = 0; std::vector<xecs::component::entity> With, Without;
    auto& A = GameMgr.getOrCreateArchetype<place, big, tiny>(); auto& B = GameMgr.getOrCreateArchetype<place>();
    for (int i = 0; i < N; ++i) With   .push_back(A.CreateEntity([&](place& P, big& G, tiny& S) noexcept { P.m_Id = i; G.m_Id = 100 + i; S.m_Id = short(200 + i); }));
    for (int i = 0; i < N; ++i) Without.push_back(B.CreateEntity([&](place& P) noexcept { P.m_Id = i; }));

    // read, one that is asked for and two that may be there
    for (int i = 0; i < N; ++i)
    {
        (void)GameMgr.findEntity(With[i], [&](const place& P, const big* pG, const tiny* pS) noexcept
            { if (P.m_Id != i || !pG || pG->m_Id != 100 + i || !pS || pS->m_Id != 200 + i) { ++Bad; std::printf("FAIL row %d: place %d big %d tiny %d\n", i, P.m_Id, pG ? pG->m_Id : -1, pS ? int(pS->m_Id) : -1); } });
        (void)GameMgr.findEntity(Without[i], [&](const place& P, const big* pG, tiny* pS) noexcept { if (P.m_Id != i || pG || pS) { ++Bad; std::printf("FAIL row %d: it has none, and got one\n", i); } });
    }
    // write through one: only its own changes
    (void)GameMgr.findEntity(With[5], [&](place&, big* pG) noexcept { if (pG) pG->m_Id = 999; });
    for (int i = 0; i < N; ++i) (void)GameMgr.findEntity(With[i], [&](const big& G) noexcept { if (G.m_Id != (i == 5 ? 999 : 100 + i)) { ++Bad; std::printf("FAIL after a write to row 5, row %d holds %d\n", i, G.m_Id); } });
    std::printf(Bad ? "%d wrong\n" : "all good\n", Bad); return Bad ? 1 : 0;
}
