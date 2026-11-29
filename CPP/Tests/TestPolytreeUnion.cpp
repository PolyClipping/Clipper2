#include <gtest/gtest.h>
#include "clipper2/clipper.h"

using namespace Clipper2Lib;

TEST(Clipper2Tests, TestPolytreeUnion) {
  Paths64 subject;
  subject.push_back(MakePath({ 0,0, 0,5, 5,5, 5,0 }));
  subject.push_back(MakePath({ 1,1, 1,6, 6,6, 6,1 }));
  Clipper64 clipper;
  clipper.AddSubject(subject);
  PolyTree64 solution;
  Paths64 open_paths;
  if (IsPositive(subject[0]))
    clipper.Execute(ClipType::Union,
      FillRule::Positive, solution, open_paths);
  else
  {
    //because clipping ops normally return Positive solutions
    clipper.ReverseSolution(true);
    clipper.Execute(ClipType::Union,
      FillRule::Negative, solution, open_paths);
  }
  EXPECT_EQ(open_paths.size(), 0);
  ASSERT_EQ(solution.Count(), 1);
  EXPECT_EQ(solution[0]->Polygon().size(), 8);
  EXPECT_EQ(IsPositive(subject[0]), IsPositive(solution[0]->Polygon()));
}

TEST(Clipper2Tests, TestPolytreeUnion2) { // #987
  Paths64 subject;
  subject.push_back(MakePath({ 534, 1024, 534, -800, 1026, -800, 1026, 1024 }));
  subject.push_back(MakePath({ 1, 1024, 8721, 1024, 8721, 1920, 1, 1920 }));
  subject.push_back(MakePath({ 30, 1024, 30, -800, 70, -800, 70, 1024 }));
  subject.push_back(MakePath({ 1, 1024, 1, -1024, 3841, -1024, 3841, 1024 }));
  subject.push_back(MakePath({ 3900, -1024, 6145, -1024, 6145, 1024, 3900, 1024 }));
  subject.push_back(MakePath({ 5884, 1024, 5662, 1024, 5662, -1024, 5884, -1024 }));
  subject.push_back(MakePath({ 534, 1024, 200, 1024, 200, -800, 534, -800 }));
  subject.push_back(MakePath({ 200, -800, 200, 1024, 70, 1024, 70, -800 }));
  subject.push_back(MakePath({ 1200, 1920, 1313, 1920, 1313, -800, 1200, -800 }));
  subject.push_back(MakePath({ 6045, -800, 6045, 1024, 5884, 1024, 5884, -800 }));

  Clipper64 clipper;
  clipper.AddSubject(subject);
  PolyTree64 solution;
  Paths64 open_paths;
    clipper.Execute(ClipType::Union, FillRule::EvenOdd, solution, open_paths);

  ASSERT_EQ(solution.Count(), 1);
  EXPECT_EQ(solution[0]->Count(), 1);
}

TEST(Clipper2Tests, TestPolytreeUnion3)
{
  Paths64 subject;
  subject.push_back(MakePath({
	-120927680, 590077597,
	-120919386, 590077307,
	-120919432, 590077309,
	-120919451, 590077309,
	-120919455, 590077310,
	-120099297, 590048669,
	-120928004, 590077608,
	-120902794, 590076728,
	-120919444, 590077309,
	-120919450, 590077309,
	-120919842, 590077323,
	-120922852, 590077428,
	-120902452, 590076716,
	-120902455, 590076716,
	-120912590, 590077070,
	11914491, 249689797
      }));

  Clipper64 clipper;
  clipper.AddSubject(subject);
  Clipper2Lib::PolyTree64 solution;
  clipper.Execute(ClipType::Union, FillRule::EvenOdd, solution);
}

TEST(Clipper2Tests, TestPolytreeUnion4) // #15
{
  // T's long edge runs within half a unit inside Q's, so two of T's vertices test inside Q though the third is far out
  // T and Q must stay siblings when other rings change the sweep owner chain
  const Path64 t = MakePath(std::vector<int64_t>{ 4748932818, -23578113538, -3129393671, -35034508648, 1654977405,
    -36206664564 });
  const Path64 q = MakePath(std::vector<int64_t>{ -37415879889, 51928432191, -147238353879, -107771683778,
    -83358307491, -151700673374, 26464166499, 7999442595 });
  const auto box = [](int64_t left, int64_t top, int64_t right, int64_t bottom)
  {
    return MakePath(std::vector<int64_t>{ left, top, right, top, right, bottom, left, bottom });
  };
  // two bars on the left that the sweep chains Q's nesting through
  const Path64 bar1 = box(-200000000000, -160000000000, -199999999990, -107771683778);
  const Path64 bar2 = box(-300000000000, -170000000000, -299999999990, -107771683778);
  // the same second bar reaching down to Q's lowest point, so it is placed before Q
  const Path64 long_bar2 = box(-300000000000, -170000000000, -299999999990, 51928432191);
  // a frame whose hole holds everything else
  const Path64 frame = box(-500000000000, -500000000000, 500000000000, 500000000000);
  const Path64 frame_hole = box(-400000000000, 400000000000, 400000000000, -400000000000);
  // a small box between T and Q when T closes
  const Path64 gap_box = box(0, -36206664570, 16, -36206664560);
  // a square beyond 2^44 that shares no scanline with T and Q
  const Path64 far = box(0, int64_t(1) << 45, 16, (int64_t(1) << 45) + 16);
  // two legs left of Q that join above it, after Q closes against the right leg
  const Path64 fork = MakePath(std::vector<int64_t>{ -1000000000000, -200000000000, -999999999904, -200000000000,
    -999999999904, 200000000000, -999999999936, 200000000000, -999999999936, -175000000000, -999999999968,
    -175000000000, -999999999968, 200000000000, -1000000000000, 200000000000 });

  const auto check = [&](const Paths64& subject, bool framed, size_t count)
  {
    Clipper64 clipper;
    clipper.AddSubject(subject);
    clipper.AddClip({ q });
    PolyTree64 solution;
    clipper.Execute(ClipType::Union, FillRule::NonZero, solution);

    if (framed)
    {
      ASSERT_EQ(solution.Count(), 1);
      ASSERT_EQ(solution[0]->Count(), 1);
    }

    const PolyPath64& rings = framed ? *solution[0]->Child(0) : solution;

    ASSERT_EQ(rings.Count(), count);

    for (size_t i = 0; i < rings.Count(); ++i)
      EXPECT_EQ(rings.Child(i)->Count(), 0);
  };

  check({ t }, false, 2);
  check({ t, bar1, bar2 }, false, 4);
  check({ t, bar1, bar2, frame, frame_hole }, true, 4);
  check({ t, bar1, long_bar2, frame, frame_hole }, true, 4);
  check({ t, gap_box }, false, 3);
  check({ t, far }, false, 3);
  check({ t, fork }, false, 3);
}
