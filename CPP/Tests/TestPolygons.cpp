#include <gtest/gtest.h>
#include "clipper2/clipper.h"
#include "ClipFileLoad.h"
#include <stdexcept>
inline Clipper2Lib::PathD MakeRandomPath(int width, int height, unsigned vertCnt)
{
  Clipper2Lib::PathD result;
  result.reserve(vertCnt);
  for (unsigned i = 0; i < vertCnt; ++i)
    result.push_back(Clipper2Lib::PointD(double(rand()) / RAND_MAX * width, double(rand()) / RAND_MAX * height));
  return result;
}
template <size_t N>
inline bool IsInList(int num, const int (&intArray)[N])
{
  const int* list = &intArray[0];
  for (int cnt = N; cnt; --cnt)
    if (num == *list++) return true;
  return false;
}
TEST(Clipper2Tests, TestMultiplePolygons)
{
  std::ifstream ifs("Polygons.txt");
  ASSERT_TRUE(ifs.good());
  const int start_num = 1;
  const int end_num = 1000;
  int test_number = start_num;
  while (test_number <= end_num)
  {
    Clipper2Lib::Paths64 subject, subject_open, clip;
    Clipper2Lib::Paths64 solution, solution_open;
    Clipper2Lib::ClipType ct;
    Clipper2Lib::FillRule fr;
    int64_t stored_area, stored_count;
    if (!LoadTestNum(ifs, test_number,
      subject, subject_open, clip, stored_area, stored_count, ct, fr)) break;
    // check Paths64 solutions
    Clipper2Lib::Clipper64 c;
    c.AddSubject(subject);
    c.AddOpenSubject(subject_open);
    c.AddClip(clip);
    c.Execute(ct, fr, solution, solution_open);
    const int64_t measured_area = static_cast<int64_t>(Area(solution));
    const int64_t measured_count = static_cast<int64_t>(solution.size() + solution_open.size());
    // check the polytree variant too
    Clipper2Lib::PolyTree64 solution_polytree;
    Clipper2Lib::Paths64 solution_polytree_open;
    Clipper2Lib::Clipper64 clipper_polytree;
    clipper_polytree.AddSubject(subject);
    clipper_polytree.AddOpenSubject(subject_open);
    clipper_polytree.AddClip(clip);
    clipper_polytree.Execute(ct, fr, solution_polytree, solution_polytree_open);
    const int64_t measured_area_polytree =
      static_cast<int64_t>(solution_polytree.Area());
    const auto solution_polytree_paths = PolyTreeToPaths64(solution_polytree);
    const int64_t measured_count_polytree =
      static_cast<int64_t>(solution_polytree_paths.size());
    // check polygon counts
    if (stored_count <= 0)
      ; // skip count
    else if (IsInList(test_number, { 120, 121, 130, 138,
      140, 148, 163, 165, 166, 167, 168, 172, 173, 175, 178, 180 }))
      EXPECT_NEAR(measured_count, stored_count, 5) << " in test " << test_number;
    else if (IsInList(test_number, { 126 }))
      EXPECT_NEAR(measured_count, stored_count, 3) << " in test " << test_number;
    else if (IsInList(test_number, { 16, 27, 181 }))
      EXPECT_NEAR(measured_count, stored_count, 2) << " in test " << test_number;
    else if (test_number >= 120 && test_number <= 184)
      EXPECT_NEAR(measured_count, stored_count, 2) << " in test " << test_number;
    else if (IsInList(test_number, { 23, 45, 87, 102, 111, 113, 191 }))
      EXPECT_NEAR(measured_count, stored_count, 1) << " in test " << test_number;
    else
      EXPECT_EQ(measured_count, stored_count) << " in test " << test_number;
    // check polygon areas
    if (stored_area <= 0)
      ; // skip area
    else if (IsInList(test_number, { 19, 22, 23, 24 }))
      EXPECT_NEAR(measured_area, stored_area, 0.5 * measured_area) << " in test " << test_number;
    else if (test_number == 193)
      EXPECT_NEAR(measured_area, stored_area, 0.2 * measured_area) << " in test " << test_number;
    else if (test_number == 63)
      EXPECT_NEAR(measured_area, stored_area, 0.1 * measured_area) << " in test " << test_number;
    else if (test_number == 16)
      EXPECT_NEAR(measured_area, stored_area, 0.075 * measured_area) << " in test " << test_number;
    else if (test_number == 26)
      EXPECT_NEAR(measured_area, stored_area, 0.05 * measured_area) << " in test " << test_number;
    else if (IsInList(test_number, { 15, 52, 53, 54, 59, 60, 64, 66, 117, 119, 184 }))
      EXPECT_NEAR(measured_area, stored_area, 0.02 * measured_area) << " in test " << test_number;
    else
      EXPECT_NEAR(measured_area, stored_area, 0.01 * measured_area) << " in test " << test_number;
    EXPECT_EQ(measured_count, measured_count_polytree)
      << " in test " << test_number;
    EXPECT_EQ(measured_area, measured_area_polytree)
      << " in test " << test_number;
    ++test_number;
  }
  //EXPECT_GE(test_number, 188);
  Clipper2Lib::PathsD subjd, clipd, solutiond;
  Clipper2Lib::FillRule frd = Clipper2Lib::FillRule::NonZero;
}

TEST(Clipper2Tests, TestDifferenceClampsIntersectionToSegment)
{
  // the lines of two edges cross just beyond the subject vertex at 6,6, and with
  // CLIPPER2_HI_PRECISION that crossing used to be returned unclamped, leaving a reversed contour
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 6,6, 8,2, 2,12, 3,7, 12,4 }) };
  Clipper2Lib::Paths64 clip = { Clipper2Lib::MakePath({ 10,3, 7,12, 3,1, 2,11, 11,2, 1,8 }) };
  Clipper2Lib::Paths64 solution = Clipper2Lib::Difference(subject, clip, Clipper2Lib::FillRule::EvenOdd);

  EXPECT_TRUE(std::all_of(solution.begin(), solution.end(),
    [](const Clipper2Lib::Path64& path) { return Clipper2Lib::IsPositive(path); }));
}

#if defined(CLIPPER2_HI_PRECISION) && CLIPPER2_HI_PRECISION
TEST(Clipper2Tests, TestHiPrecisionIntersectNearSegmentEnd)
{
  using Clipper2Lib::Point64;
  using Clipper2Lib::PointD;
  Point64 ip;
  PointD ipd;

  // the crossing at 10,10 is inside the first segment, though a rounded crossing can't tell
  const Point64 a(1000000000, 1000000000), b(0, 0), c(10, 10), d(-999999990, -999999989);
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(a, b, c, d, ip));
  EXPECT_EQ(ip, Point64(10, 10));
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(PointD(a), PointD(b), PointD(c), PointD(d), ipd));
  EXPECT_NEAR(ipd.x, 10, 1e-6);
  EXPECT_NEAR(ipd.y, 10, 1e-6);

  // the crossing is beside the first segment's start, where a rounded crossing cancels to that start
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(PointD(1e12, 0.0), PointD(0.0, 1e12), PointD(0.0, 1e-5),
    PointD(1e12, 1e-5), ipd));
  EXPECT_DOUBLE_EQ(ipd.x, 1e12);
  EXPECT_DOUBLE_EQ(ipd.y, 1e-5);
  using PointF = Clipper2Lib::Point<float>;
  PointF ipf;
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(PointF(1e12f, 0.0f), PointF(0.0f, 1e12f), PointF(0.0f, 1e-5f),
    PointF(1e12f, 1e-5f), ipf));
  EXPECT_FLOAT_EQ(ipf.x, 1e12f);
  EXPECT_FLOAT_EQ(ipf.y, 1e-5f);

  // long double ends that differ by less than double's precision are still told apart
  using PointL = Clipper2Lib::Point<long double>;
  const long double tiny = std::ldexp(1.0L, 4 - std::numeric_limits<long double>::digits);
  PointL ipl;
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(PointL(1 + tiny, 0.0L), PointL(1.0L, 1.0L), PointL(1 + tiny / 2, 0.0L),
    PointL(1 + tiny / 2, 1.0L), ipl));
  EXPECT_EQ(ipl, PointL(1 + tiny / 2, 0.5L));

  // the crossing at m is inside the first segment, though products of such short vectors underflow
  const PointD m(std::ldexp(1.0, -530), std::ldexp(1.0, -530));
  const PointD n(2 * m.x, (2 + std::ldexp(1.0, -51)) * m.y);
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(PointD(0.0, 0.0), PointD(1.0, 1.0), m, n, ipd));
  EXPECT_TRUE(ipd.x >= m.x && ipd.x <= n.x && ipd.y >= m.y && ipd.y <= n.y);

  // the lines cross at 0,0, beyond the first segment's second end
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(Point64(500000001, 500000001), Point64(500000000, 500000000),
    Point64(0, 0), Point64(1000000000, 999999999), ip));
  EXPECT_EQ(ip, Point64(500000000, 500000000));

  // segments leaving a shared vertex meet exactly there
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(Point64(889821762, 0), Point64(441613919, -370558076),
    Point64(889821762, 0), Point64(665717839, -185279037), ip));
  EXPECT_EQ(ip, Point64(889821762, 0));

  // near parallel lines at huge coordinates, whose rounded crossing lands far outside both segments
  const Point64 e(882221495591671156, -709114218932650014), f(-1988259314537543047, 880639977513308803);
  const Point64 g(2169548593363292491, -1422072706116861579), h(1389069062445448553, -989820866934225391);
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(e, f, g, h, ip));
  EXPECT_TRUE(ip.x >= f.x && ip.x <= e.x && ip.y >= e.y && ip.y <= f.y);

  // narrower coordinate types are classified in 64 bits
  using Point16 = Clipper2Lib::Point<int16_t>;
  Point16 ip16;
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(Point16(0, 0), Point16(20000, 100), Point16(10000, 100),
    Point16(30000, 150), ip16));
  EXPECT_EQ(ip16, Point16(20000, 100));
  using Point32 = Clipper2Lib::Point<int32_t>;
  Point32 ip32;
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(Point32(800000000, 0), Point32(1000000000, 100),
    Point32(1100000000, 200), Point32(1400000000, 300), ip32));
  EXPECT_EQ(ip32, Point32(1000000000, 100));
}
#endif

TEST(Clipper2Tests, TestIntersectInt32SpanBeyondIntMax)
{
  // the segments' spans overflow int, so their ends must be subtracted in 64 bits
  using Point32 = Clipper2Lib::Point<int32_t>;
  Point32 ip;
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(Point32(-2000000000, -1000000000), Point32(2000000000, 1000000000),
    Point32(-1000000000, 2000000000), Point32(1000000000, -2000000000), ip));
  EXPECT_EQ(ip, Point32(0, 0));
}

TEST(Clipper2Tests, TestHorzSpikes) //#720
{
  Clipper2Lib::Paths64 paths = {
    Clipper2Lib::MakePath({1600,0, 1600,100, 2050,100, 2050,300, 450,300, 450, 0}),
    Clipper2Lib::MakePath({1800,200, 1800,100, 1600,100, 2000,100, 2000,200}) };
  std::cout << paths << std::endl;
  Clipper2Lib::Clipper64 c;
  c.AddSubject(paths);
  c.Execute(Clipper2Lib::ClipType::Union, Clipper2Lib::FillRule::NonZero, paths);
  EXPECT_GE(paths.size(), 1);
}

TEST(Clipper2Tests, TestUnionKeepsIntersectionInScanbeam)
{
  // the clip edge leaving -28785,-61 starts almost on the subject's flat edge, so their intersection
  // is computed just below the scanbeam, and clamping it used to leave it 6 units before that vertex
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ -69425,73, -33569,-35, -24000,-87 }) };
  Clipper2Lib::Paths64 clip = {
    Clipper2Lib::MakePath({ -3862,183, -33569,-35, -28785,-61, -26393,-75, -24000,-87 }) };
  Clipper2Lib::Paths64 solution = Clipper2Lib::Union(subject, clip, Clipper2Lib::FillRule::EvenOdd);

  ASSERT_EQ(solution.size(), 1);
  EXPECT_EQ(solution[0].size(), 4);
  EXPECT_EQ(Clipper2Lib::Area(solution), 2230933);
}

TEST(Clipper2Tests, TestCollinearOnMacOs) //#777
{
  Clipper2Lib::Paths64 subject;
  subject.push_back(Clipper2Lib::MakePath({ 0, -453054451,0, -433253797,-455550000, 0 }));
  subject.push_back(Clipper2Lib::MakePath({ 0, -433253797,0, 0,-455550000, 0 }));
  Clipper2Lib::Clipper64 clipper;
  clipper.PreserveCollinear(false);
  clipper.AddSubject(subject);
  Clipper2Lib::Paths64 solution;
  clipper.Execute(Clipper2Lib::ClipType::Union, Clipper2Lib::FillRule::NonZero, solution);
  ASSERT_EQ(solution.size(), 1);
  EXPECT_EQ(solution[0].size(), 3);
  EXPECT_EQ(IsPositive(subject[0]), IsPositive(solution[0]));
}

#ifdef USINGZ
TEST(Clipper2Tests, TestExecuteAfterZCallbackThrows)
{
  // a clipper must be left clean when an exception escapes Execute
  Clipper2Lib::Paths64 subject = {
    Clipper2Lib::MakePath({ 0,0, 100,0, 100,100, 0,100 }),
    Clipper2Lib::MakePath({ 50,50, 150,50, 150,150, 50,150 }) };
  Clipper2Lib::Paths64 clip = { Clipper2Lib::MakePath({ 20,-10, 80,-10, 80,200, 20,200 }) };

  Clipper2Lib::Clipper64 fresh;
  fresh.AddSubject(subject);
  fresh.AddClip(clip);
  Clipper2Lib::Paths64 expected;
  fresh.Execute(Clipper2Lib::ClipType::Xor, Clipper2Lib::FillRule::NonZero, expected);

  Clipper2Lib::Clipper64 clipper;
  clipper.AddSubject(subject);
  clipper.AddClip(clip);
  int calls = 0;
  clipper.SetZCallback([&calls](const Clipper2Lib::Point64&, const Clipper2Lib::Point64&,
    const Clipper2Lib::Point64&, const Clipper2Lib::Point64&, Clipper2Lib::Point64&)
    {
      if (++calls == 3) throw std::runtime_error("Z callback");
    });
  Clipper2Lib::Paths64 solution;
  EXPECT_THROW(clipper.Execute(Clipper2Lib::ClipType::Xor, Clipper2Lib::FillRule::NonZero, solution),
    std::runtime_error);

  clipper.SetZCallback(nullptr);
  clipper.Execute(Clipper2Lib::ClipType::Xor, Clipper2Lib::FillRule::NonZero, solution);
  EXPECT_EQ(solution, expected);
}

TEST(Clipper2Tests, TestZCallbackAtCrossingJoin) // PolyClipping/Clipper2#16
{
  using Clipper2Lib::Point64;
  // (2,2) is created by CheckJoinRight after the crossing of subject (2,3)-(0,0) and clip (0,5)-(3,0)
  Clipper2Lib::Paths64 subject = {
    { Point64(0, 2, 1), Point64(2, 3, 2), Point64(0, 0, 3) },
    { Point64(0, 5, 4), Point64(3, 3, 5), Point64(0, 0, 6) } };
  Clipper2Lib::Paths64 clip = { { Point64(3, 0, 7), Point64(2, 4, 8), Point64(0, 5, 9) } };

  Clipper2Lib::Clipper64 clipper;
  clipper.SetZCallback([](const Point64& e1bot, const Point64& e1top, const Point64& e2bot, const Point64& e2top,
    Point64& pt)
    {
      pt.z = e1bot.z * 1000 + e1top.z * 100 + e2bot.z * 10 + e2top.z;
    });
  clipper.AddSubject(subject);
  clipper.AddClip(clip);
  Clipper2Lib::Paths64 solution;
  clipper.Execute(Clipper2Lib::ClipType::Intersection, Clipper2Lib::FillRule::NonZero, solution);

  ASSERT_EQ(solution.size(), 1);
  ASSERT_EQ(solution[0], Clipper2Lib::MakePath({ 2,4, 0,5, 2,2 }));
  EXPECT_EQ(solution[0][2].z, 2397);
}
#endif

TEST(Clipper2Tests, TestXorDivergingSharedEdges) // PolyClipping/Clipper2#13
{
  // the paths share edges that diverge at 33889,18931 by less than half a unit for several scanbeams
  Clipper2Lib::Paths64 subject, clip;
  subject.push_back(Clipper2Lib::MakePath({
      97513,3213, 97542,3449, 97548,169199, 97559,169465, 97626,170263, 97663,170547, 97747,170984, 97915,171671,
      97999,171956, 98156,172387, 98420,173010, 98536,173254, 98766,173674, 99129,174259, 99290,174494, 99585,174873,
      100292,175675, 133417,208800, 133586,209021, 133442,209203, 129002,213655, 128782,213824, 128600,213682,
      7772,92854, 7604,92634, 7752,92446, 13507,86686, 13738,86509, 14008,86472, 26760,86465, 27036,86453,
      27811,86385, 28080,86349, 28535,86262, 29186,86101, 29446,86025, 29917,85856, 30530,85596, 30783,85475,
      31229,85228, 31842,84841, 32182,84600, 32810,84072, 33032,83862, 33342,83530, 33958,82797, 34128,82575,
      34408,82159, 34675,81711, 34805,81471, 35000,81054, 35259,80418, 35352,80157, 35483,79709, 35634,79071,
      35688,78786, 35750,78289, 35820,77190, 35816,24593, 35807,24353, 35739,23457, 35684,23032, 35633,22770,
      35468,22076, 35370,21745, 35176,21200, 35042,20881, 34747,20272, 34566,19941, 34037,19135, 33889,18931,
      33621,18600, 32723,17588, 32698,3608, 32710,3376, 32737,3177, 97246,3177 }));
  clip.push_back(Clipper2Lib::MakePath({
      97512,3212, 97542,3449, 97548,169199, 97559,169465, 97626,170263, 97663,170547, 97747,170984, 97915,171671,
      97999,171956, 98156,172387, 98420,173010, 98536,173254, 98766,173674, 99129,174259, 99290,174494, 99585,174873,
      100292,175675, 133417,208800, 133586,209021, 133442,209203, 129002,213655, 128782,213824, 128600,213682,
      7772,92854, 7604,92634, 7752,92446, 13507,86686, 13738,86509, 14008,86472, 26760,86465, 27036,86453,
      27811,86385, 28080,86349, 28535,86262, 29186,86101, 29446,86025, 29917,85856, 30530,85596, 30783,85475,
      31229,85228, 31842,84841, 32182,84600, 32810,84072, 33032,83862, 33342,83530, 33958,82797, 34128,82575,
      34408,82159, 34675,81711, 34805,81471, 35000,81054, 35259,80418, 35352,80157, 35483,79709, 35634,79071,
      35688,78786, 35750,78289, 35820,77190, 35816,24593, 35807,24353, 35739,23457, 35684,23032, 35633,22770,
      35468,22076, 35370,21745, 35176,21200, 35042,20881, 34747,20272, 34566,19941, 34037,19135, 33889,18931,
      33622,18601, 33118,18033, 33040,17609, 33017,3570, 33032,3337, 33058,3177, 97246,3177 }));

  Clipper2Lib::Paths64 solution = Clipper2Lib::Xor(subject, clip, Clipper2Lib::FillRule::EvenOdd);
  Clipper2Lib::Paths64 swapped = Clipper2Lib::Xor(clip, subject, Clipper2Lib::FillRule::EvenOdd);
  ASSERT_FALSE(solution.empty());
  ASSERT_FALSE(swapped.empty());

  for (const Clipper2Lib::Path64& path : solution)
    EXPECT_TRUE(Clipper2Lib::IsPositive(path));

  for (const Clipper2Lib::Path64& path : swapped)
    EXPECT_TRUE(Clipper2Lib::IsPositive(path));

  EXPECT_EQ(Clipper2Lib::Area(solution), Clipper2Lib::Area(swapped));
}

TEST(Clipper2Tests, TestDifferenceRoundsIntersections) // PolyClipping/Clipper2#13
{
  // the exact difference has an area of 3.27; truncating its intersection points
  // reversed the only contour to an area of -3.5
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 0,10, 5,2, 7,1 }) };
  Clipper2Lib::Paths64 clip = { Clipper2Lib::MakePath({ 3,6, 6,1, 11,11 }) };
  Clipper2Lib::Paths64 solution = Clipper2Lib::Difference(subject, clip, Clipper2Lib::FillRule::NonZero);

  ASSERT_EQ(solution.size(), 1);
  EXPECT_TRUE(Clipper2Lib::IsPositive(solution[0]));
  EXPECT_NEAR(Clipper2Lib::Area(solution), 3.27, 1.0);
}

#if !defined(CLIPPER2_HI_PRECISION) || !CLIPPER2_HI_PRECISION
TEST(Clipper2Tests, TestIntersectPointIsNotFused)
{
  // both exact intersections have a coordinate of -100.5, and the tie rounds to even unless
  // the multiply and add in GetLineIntersectPt are fused into one rounding, as Clang does
  // by default on arm64 and GCC does on any target with FMA
  using Clipper2Lib::Point64;
  // reading a volatile stops the compiler folding the calls into constants without fusing
  volatile int64_t zero = 0;
  auto pt = [&zero](int64_t x, int64_t y) { return Point64(x + zero, y + zero); };
  Point64 ip;
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(pt(-207, -383), pt(350, 194), pt(347, 193), pt(-206, -384), ip));
  EXPECT_EQ(ip, Point64(66, -100));
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(pt(-383, -207), pt(194, 350), pt(193, 347), pt(-384, -206), ip));
  EXPECT_EQ(ip, Point64(-100, 66));
}

TEST(Clipper2Tests, TestIntersectSnapsToNearbyEnd)
{
  // the lines cross at (0.73, 0.09), which rounds to (1, 0), a unit beside the first segment's
  // start, and that start lies within half a unit of the second segment
  using Clipper2Lib::Point64;
  Point64 ip;
  ASSERT_TRUE(Clipper2Lib::GetLineIntersectPt(Point64(0, 0), Point64(8, 1), Point64(-12, 2), Point64(8, -1), ip));
  EXPECT_EQ(ip, Point64(0, 0));
}
#endif

TEST(Clipper2Tests, TestReusedClipperMatchesFreshClipper)
{
  // a clipper's working objects are released after each Execute, so
  // executing again on the same clipper must give the same results
  std::ifstream ifs("Polygons.txt");
  ASSERT_TRUE(ifs.good());

  for (int test_number = 1; test_number <= 100; ++test_number)
  {
    Clipper2Lib::Paths64 subject, subject_open, clip;
    Clipper2Lib::ClipType ct;
    Clipper2Lib::FillRule fr;
    int64_t stored_area, stored_count;

    if (!LoadTestNum(ifs, test_number,
      subject, subject_open, clip, stored_area, stored_count, ct, fr)) break;

    Clipper2Lib::Clipper64 reused;
    reused.AddSubject(subject);
    reused.AddOpenSubject(subject_open);
    reused.AddClip(clip);

    for (int i = 1; i <= 4; ++i)
    {
      const auto clip_type = static_cast<Clipper2Lib::ClipType>(i);
      Clipper2Lib::Clipper64 fresh, fresh_tree;
      fresh.AddSubject(subject);
      fresh.AddOpenSubject(subject_open);
      fresh.AddClip(clip);
      fresh_tree.AddSubject(subject);
      fresh_tree.AddOpenSubject(subject_open);
      fresh_tree.AddClip(clip);

      Clipper2Lib::Paths64 closed, open, fresh_closed, fresh_open;
      reused.Execute(clip_type, fr, closed, open);
      fresh.Execute(clip_type, fr, fresh_closed, fresh_open);
      EXPECT_EQ(closed, fresh_closed) << " in test " << test_number;
      EXPECT_EQ(open, fresh_open) << " in test " << test_number;

      Clipper2Lib::PolyTree64 tree, fresh_tree_result;
      reused.Execute(clip_type, fr, tree, open);
      fresh_tree.Execute(clip_type, fr, fresh_tree_result, fresh_open);
      EXPECT_EQ(PolyTreeToPaths64(tree), PolyTreeToPaths64(fresh_tree_result)) << " in test " << test_number;
      EXPECT_EQ(open, fresh_open) << " in test " << test_number;
    }
  }
}

TEST(Clipper2Tests, TestUnionKeepsHoleBetweenTouchingContours) // #17
{
  // the subject's vertex at 8467159,-916142 lies 0.35 units right of the clip's edge, so the output ring passed
  // through it from both sides and crossed itself there. The notch beyond the crossing was discarded as a twist.
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 9035040,-1518829, 8467159,-916142, 3130000,0,
    3351655,4512897, 2983653,4903454, -4290000,1480000, 2860000,-7470000 }) };
  Clipper2Lib::Paths64 clip = {
    Clipper2Lib::MakePath({ 6864912,5923282, -155381,8234882, 9645694,-2166911 }) };
  const Clipper2Lib::Point64 notch(4982938, 1198918);

  Clipper2Lib::Paths64 solution = Clipper2Lib::Union(subject, clip, Clipper2Lib::FillRule::NonZero);
  ASSERT_EQ(solution.size(), 2);

  for (const Clipper2Lib::Path64& path : solution)
    EXPECT_EQ(Clipper2Lib::PointInPolygon(notch, path), Clipper2Lib::PointInPolygonResult::IsInside);

  EXPECT_NE(Clipper2Lib::IsPositive(solution[0]), Clipper2Lib::IsPositive(solution[1]));
}

TEST(Clipper2Tests, TestDifferenceKeepsCornerWhereRingsJoin)
{
  // the edges into 10,6 bound one filled region but belonged to different output rings when they were joined near
  // 14,8, so the ring ran straight from 68,35 to 239,97 and dropped the 634.5 square units between them
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 239,97, 10,6, 148,76 }),
    Clipper2Lib::MakePath({ 93,48, 86,44, 0,3, 19,17 }) };
  Clipper2Lib::Paths64 clip = { Clipper2Lib::MakePath({ 92,48, 56,48, 6,0 }) };
  Clipper2Lib::Paths64 solution = Clipper2Lib::Difference(subject, clip, Clipper2Lib::FillRule::Negative);

  ASSERT_EQ(solution.size(), 1);
  EXPECT_EQ(Clipper2Lib::PointInPolygon(Clipper2Lib::Point64(107, 47), solution[0]),
    Clipper2Lib::PointInPolygonResult::IsInside);
}

TEST(Clipper2Tests, TestUnionKeepsHoleAroundIsland)
{
  // the notch of TestUnionKeepsHoleBetweenTouchingContours is again a twisted loop, now with an island inside it,
  // which used to stop the input from proving the notch a hole
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 9035040,-1518829, 8467159,-916142, 3130000,0,
    3351655,4512897, 2983653,4903454, -4290000,1480000, 2860000,-7470000 }),
    Clipper2Lib::MakePath({ 4950453,1244003, 4855102,1105348, 4910564,1067208, 5005915,1205863 }) };
  Clipper2Lib::Paths64 clip = {
    Clipper2Lib::MakePath({ 6864912,5923282, -155381,8234882, 9645694,-2166911 }) };
  Clipper2Lib::Paths64 solution = Clipper2Lib::Union(subject, clip, Clipper2Lib::FillRule::NonZero);
  const auto winding = [&solution](const Clipper2Lib::Point64& pt)
  {
    int result = 0;

    for (const Clipper2Lib::Path64& path : solution)
      if (Clipper2Lib::PointInPolygon(pt, path) == Clipper2Lib::PointInPolygonResult::IsInside)
        result += Clipper2Lib::IsPositive(path) ? 1 : -1;

    return result;
  };

  EXPECT_EQ(winding(Clipper2Lib::Point64(4000000, 1000000)), 0);
  EXPECT_EQ(winding(Clipper2Lib::Point64(4930000, 1150000)), 1);
}

TEST(Clipper2Tests, TestUnionKeepsHoleBesideFarCrossing) // PolyClipping/Clipper2#24
{
  // the far triangles crossed where the default build rounded x to MAX_COORD + 1, and that vertex stopped the notch
  // of TestUnionKeepsHoleBetweenTouchingContours being proven a hole
  using namespace Clipper2Lib;
  const Point64 notch(4982938, 1198918);

  for (const int64_t far_x : { MAX_COORD - 16, MAX_COORD - 8192 })
  {
    const Paths64 subject = { MakePath({ 9035040,-1518829, 8467159,-916142, 3130000,0, 3351655,4512897,
      2983653,4903454, -4290000,1480000, 2860000,-7470000 }),
      TranslatePath(MakePath({ -127,-1000, 0,1000, -4096,1000 }), far_x, 0) };
    const Paths64 clip = { MakePath({ 6864912,5923282, -155381,8234882, 9645694,-2166911 }),
      TranslatePath(MakePath({ 0,-900, -120,1100, -1024,1100 }), far_x, 0) };
    Clipper64 clipper;
    clipper.AddSubject(subject);
    clipper.AddClip(clip);
    Paths64 solution;
    clipper.Execute(ClipType::Union, FillRule::NonZero, solution);
    const Rect64 bounds = GetBounds(solution);
    EXPECT_TRUE(bounds.left >= MIN_COORD && bounds.right <= MAX_COORD && bounds.top >= MIN_COORD &&
      bounds.bottom <= MAX_COORD) << far_x;
    int outers = 0, holes = 0;

    for (const Path64& path : solution)
      if (PointInPolygon(notch, path) == PointInPolygonResult::IsInside) ++(IsPositive(path) ? outers : holes);

    EXPECT_EQ(outers, 1) << far_x;
    EXPECT_EQ(holes, 1) << far_x;

    PolyTree64 tree;
    clipper.Execute(ClipType::Union, FillRule::NonZero, tree);
    int tree_holes = 0;

    for (const auto& outer : tree)
    {
      if (PointInPolygon(notch, outer->Polygon()) != PointInPolygonResult::IsInside) continue;

      for (const auto& hole : *outer)
        tree_holes += PointInPolygon(notch, hole->Polygon()) == PointInPolygonResult::IsInside;
    }

    EXPECT_EQ(tree_holes, 1) << far_x;
  }
}

// true when there is output and all of it lies within the coordinate range
static bool HasOutputInRange(const Clipper2Lib::Paths64& paths)
{
  using namespace Clipper2Lib;
  const Rect64 bounds = GetBounds(paths);
  return !paths.empty() && bounds.left >= MIN_COORD && bounds.right <= MAX_COORD && bounds.top >= MIN_COORD &&
    bounds.bottom <= MAX_COORD;
}

static Clipper2Lib::Paths64 UnionTree(const Clipper2Lib::Paths64& subject, Clipper2Lib::PolyTree64& tree)
{
  using namespace Clipper2Lib;
  Clipper64 clipper;
  clipper.AddSubject(subject);
  EXPECT_TRUE(clipper.Execute(ClipType::Union, FillRule::NonZero, tree));
  return PolyTreeToPaths64(tree);
}

// each path's vertices in order of x then y, and the paths in order, so rings compare whatever their start and turn
static Clipper2Lib::Paths64 SortedVertexSets(Clipper2Lib::Paths64 paths)
{
  using namespace Clipper2Lib;
  const auto less = [](const Point64& a, const Point64& b) { return a.x != b.x ? a.x < b.x : a.y < b.y; };

  for (Path64& path : paths)
    std::sort(path.begin(), path.end(), less);

  std::sort(paths.begin(), paths.end(), [&less](const Path64& a, const Path64& b)
    { return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), less); });
  return paths;
}

TEST(Clipper2Tests, TestSweepKeepsEdgeXWithinEdge)
{
  // x interpolated along an edge this long rounded past the edge's end, there MAX_COORD + 1. The triangles of each
  // separate pair are a unit apart, yet that x put their parallel edges out of order and joined them
  using namespace Clipper2Lib;
  const int64_t m = MAX_COORD;
  const auto pt = [](int64_t x, int64_t y) { return Point64(x, y); };

  for (const int64_t shift : { int64_t(0), int64_t(-1) })
  {
    const Paths64 separate = TranslatePaths(Paths64{ { pt(0, 0), pt(m, 0), pt(0, m) },
      { pt(1, m), pt(m, 1), pt(m, m) } }, shift, 0);
    EXPECT_EQ(SortedVertexSets(Union(separate, FillRule::NonZero)), SortedVertexSets(separate)) << shift;
    PolyTree64 tree;
    const Paths64 tree_paths = UnionTree(separate, tree);
    ASSERT_EQ(tree.Count(), 2) << shift;
    EXPECT_EQ(tree[0]->Count() + tree[1]->Count(), 0) << shift;
    EXPECT_EQ(SortedVertexSets(tree_paths), SortedVertexSets(separate)) << shift;
  }

  const Paths64 crossing = { { pt(0, 0), pt(m, -m), pt(0, -m) },
    { pt(m, -m + 129), pt(m - 256, -m + 1), pt(m, -m + 1) } };
  PolyTree64 tree;
  EXPECT_TRUE(HasOutputInRange(Union(crossing, FillRule::NonZero)));
  EXPECT_TRUE(HasOutputInRange(UnionTree(crossing, tree)));

  // looking ahead from the open path's horizontal, x on the clip's left edge rounded past that edge's top and
  // skipped where the path enters the clip
  Clipper64 clipper;
  clipper.AddOpenSubject({ { pt(0, m - 1), pt(1, m - 1), pt(m - 1, 4) } });
  clipper.AddClip({ { pt(0, m), pt(m, m), pt(m, 3), pt(m - 3, 3) } });
  Paths64 closed, open;
  ASSERT_TRUE(clipper.Execute(ClipType::Intersection, FillRule::NonZero, closed, open));
  const Paths64 inside = { { pt(1, m - 1), pt(m - 1, 4) } };
  EXPECT_EQ(open, inside);
}

TEST(Clipper2Tests, TestUnionKeepsProjectedCrossingInRange)
{
  // the crossing computed outside the scanbeam moves onto the flatter edge, and rounding the projection along that
  // edge's 2^61 width put it at MIN_COORD - 1
  using namespace Clipper2Lib;
  const int64_t m = MAX_COORD;
  const auto pt = [](int64_t x, int64_t y) { return Point64(x, y); };
  const Paths64 subject = { { pt(-m + 1, -m + 1000), pt(-m + 1, -m), pt(-m, -m) },
    { pt(0, -m + 1000), pt(-m, -m + 16), pt(0, -m + 16) } };
  PolyTree64 tree;
  EXPECT_TRUE(HasOutputInRange(Union(subject, FillRule::NonZero)));
  EXPECT_TRUE(HasOutputInRange(UnionTree(subject, tree)));
}

TEST(Clipper2Tests, TestUnionKeepsTrianglesApartAtFarLookahead)
{
  // the long edge passes through the end of the small triangle's horizontal. Extrapolated to y = -d, that edge's x
  // lies 2^64 away, past int64, and the wrong x joined the triangles where they touch
  using namespace Clipper2Lib;
  const int64_t d = int64_t(1) << 32;
  const auto pt = [](int64_t x, int64_t y) { return Point64(x, y); };

  for (const int64_t shift : { int64_t(0), -(int64_t(1) << 40) })
  {
    const Paths64 triangles = TranslatePaths(Paths64{ { pt(0, 1), pt(2 * d, -1), pt(2 * d, 1) },
      { pt(d, 0), pt(d - 2, 0), pt(d, -d) } }, shift, 0);

    for (const FillRule fill_rule : { FillRule::NonZero, FillRule::EvenOdd })
      EXPECT_EQ(SortedVertexSets(Union(triangles, fill_rule)), SortedVertexSets(triangles)) << shift;
  }
}

TEST(Clipper2Tests, TestUnionKeepsThinLobe)
{
  // the crossing rounds onto a vertex beside it, leaving one lobe a triangle about 140 long and 1.4 wide that two
  // close vertices made look like an artefact
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 4983885,1171476, 4983984,1171376, 4983788,1171580,
    4983894,1171485 }) };
  Clipper2Lib::Paths64 solution = Clipper2Lib::Union(subject, Clipper2Lib::FillRule::NonZero);
  int winding = 0;

  for (const Clipper2Lib::Path64& path : solution)
  {
    if (Clipper2Lib::PointInPolygon(Clipper2Lib::Point64(4983888, 1171474), path) ==
      Clipper2Lib::PointInPolygonResult::IsInside)
      winding += Clipper2Lib::IsPositive(path) ? 1 : -1;
  }

  EXPECT_EQ(winding, 1);
}

TEST(Clipper2Tests, TestSelfClipKeepsConvergingEdges) // PolyClipping/Clipper2#22
{
  // the edges from 1,4 and 1,2 meet at 0,0 and lie half a unit apart at y = 2, where rounding gave them one x
  const Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 0,0, 1,4, 1,2 }) };

  EXPECT_EQ(Clipper2Lib::Area(Clipper2Lib::Intersect(subject, subject, Clipper2Lib::FillRule::NonZero)), 1);
  EXPECT_TRUE(Clipper2Lib::Xor(subject, subject, Clipper2Lib::FillRule::NonZero).empty());
}

TEST(Clipper2Tests, TestSelfClipKeepsSpike) // PolyClipping/Clipper2#28
{
  // at y = 5 the edge from 6,8 to 9,1 lies 2/7 right of the minimum at 7,5 and rounds onto it, and its top is in
  // line with the minimum's right bound, so the two edges seem to run together
  const Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 1,1, 1,8, 4,5, 6,8, 9,1, 8,3, 7,5 }) };

  EXPECT_EQ(Clipper2Lib::Area(Clipper2Lib::Union(subject, subject, Clipper2Lib::FillRule::NonZero)), 22);
  EXPECT_EQ(Clipper2Lib::Area(Clipper2Lib::Intersect(subject, subject, Clipper2Lib::FillRule::NonZero)), 22);
}

TEST(Clipper2Tests, TestSelfClipSkipsTiedCrossings) // PolyClipping/Clipper2#28
{
  // at y = 8 the edge from 0,10 to 3,0 lies 0.4 left of the minimum at 1,8, and at y = 15 the edges from 17,22 and
  // 14,28 lie 0.45 and 0.2 left of the minimum at 22,15, yet all of them round onto their minimum
  const Clipper2Lib::Paths64 lobe = { Clipper2Lib::MakePath({ 3,0, 0,10, 8,4, 1,8, 1,7 }) };
  const Clipper2Lib::Paths64 spike = { Clipper2Lib::MakePath({ 30,2, 17,22, 14,28, 23,13, 22,15 }) };

  EXPECT_EQ(Clipper2Lib::Area(Clipper2Lib::Union(lobe, lobe, Clipper2Lib::FillRule::NonZero)), 6);
  EXPECT_EQ(Clipper2Lib::Area(Clipper2Lib::Intersect(lobe, lobe, Clipper2Lib::FillRule::NonZero)), 6);
  EXPECT_EQ(Clipper2Lib::Area(Clipper2Lib::Union(spike, spike, Clipper2Lib::FillRule::NonZero)), 7.5);
  EXPECT_EQ(Clipper2Lib::Area(Clipper2Lib::Intersect(spike, spike, Clipper2Lib::FillRule::NonZero)), 7.5);
}

TEST(Clipper2Tests, TestNearlyParallelBoundsKeepOrientation)
{
  // the slopes of the two edges leaving 536870913,536870915 differ by about 2^-57, so their dx values are equal
  const Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ 0,0, 268435457,268435458, 536870913,536870915 }) };

  const Clipper2Lib::Paths64 solution = Clipper2Lib::Union(subject, Clipper2Lib::FillRule::NonZero);

  ASSERT_EQ(solution.size(), 1);
  ASSERT_EQ(solution[0].size(), 3);
  // the double Area of this triangle is 0, so check the orientation exactly
  EXPECT_EQ(Clipper2Lib::CrossProductSign(solution[0][0], solution[0][1], solution[0][2]), 1);
  EXPECT_EQ(Clipper2Lib::Union(subject, Clipper2Lib::FillRule::Positive).size(), 1);
  EXPECT_TRUE(Clipper2Lib::Union(subject, Clipper2Lib::FillRule::Negative).empty());
}

TEST(Clipper2Tests, TestWideEqualDxBoundsDontCross)
{
  // both bounds leaving (2^60, 2^60 - 1) get dx 1, and this far above that vertex TopX is a few units out. In their
  // exact order the bounds were out of order in x where one ends, so the sweep crossed them there
  using namespace Clipper2Lib;
  const int64_t n = int64_t(1) << 60;
  const Path64 triangle = { Point64(3, 3), Point64(0, 0), Point64(n, n - 1) };
  const Path64 square = MakePath({ -20,0, -10,0, -10,5, -20,5 });

  for (const Paths64& subject : { Paths64{ triangle, square }, Paths64{ triangle } })
    EXPECT_EQ(SortedVertexSets(Union(subject, FillRule::NonZero)), SortedVertexSets(subject));
}

TEST(Clipper2Tests, TestEqualDxBoundsNestHoleOfSplitRing)
{
  // the dart's bounds from -29131201,7073248 have equal dx, so the sweep misses where -303486633,-199824023 meets the
  // other bound within rounding. The ring is split there after the sweep, and the hole's vertices all lie on it
  using namespace Clipper2Lib;
  const Paths64 subject = { MakePath({ -29131201,7073248, -376411335,-254818093, 0,-536870912,
    -303486633,-199824023 }) };
  const Paths64 clip = { MakePath({ -134217728,0, 0,-134217728, -285212672,0, 0,-218103808 }) };
  Clipper64 clipper;
  clipper.AddSubject(subject);
  clipper.AddClip(clip);
  PolyTree64 tree;
  ASSERT_TRUE(clipper.Execute(ClipType::Union, FillRule::EvenOdd, tree));

  ASSERT_EQ(tree.Count(), 2);
  ASSERT_EQ(tree[0]->Count() + tree[1]->Count(), 1);
  const PolyPath64* owner = tree[0]->Count() ? tree[0] : tree[1];
  const Point64 in_hole(-100000000, -75000000);
  EXPECT_EQ(PointInPolygon(in_hole, owner->Polygon()), PointInPolygonResult::IsInside);
  EXPECT_EQ(PointInPolygon(in_hole, owner->Child(0)->Polygon()), PointInPolygonResult::IsInside);
}

TEST(Clipper2Tests, TestDifferenceKeepsHoleBelowSharedTop)
{
  // the clip's edges into -9924,-5706 came within rounding of each other at a crossing three rows below that top and
  // were joined there, so the ring ran straight between their last points 4630,7834 and 1945,4019 and lost the hole
  Clipper2Lib::Paths64 subject = { Clipper2Lib::MakePath({ -9940,-5704, 6164,-4632, 4630,7836 }),
    Clipper2Lib::MakePath({ -7132,7306, -9995,-6027, -5538,2628 }) };
  Clipper2Lib::Paths64 clip = { Clipper2Lib::MakePath({ -9924,-5706, 1945,4019, 4632,7836 }) };
  Clipper2Lib::Paths64 solution = Clipper2Lib::Difference(subject, clip, Clipper2Lib::FillRule::NonZero);
  const auto winding = [&solution](const Clipper2Lib::Point64& pt)
  {
    int result = 0;

    for (const Clipper2Lib::Path64& path : solution)
      if (Clipper2Lib::PointInPolygon(pt, path) == Clipper2Lib::PointInPolygonResult::IsInside)
        result += Clipper2Lib::IsPositive(path) ? 1 : -1;

    return result;
  };

  EXPECT_EQ(winding(Clipper2Lib::Point64(-1116, 2050)), 0);
  EXPECT_EQ(winding(Clipper2Lib::Point64(0, 0)), 1);
}
