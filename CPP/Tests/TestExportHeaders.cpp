#include <gtest/gtest.h>
#include "clipper2/clipper.h"
#include "clipper2/clipper.core.h"
#include "clipper2/clipper.export.h"

using namespace Clipper2Lib;

static bool CreatePolyPath64FromCPolyPath(CPolyPath64& v, PolyPath64& owner)
{
  int64_t poly_len = *v++, child_count = *v++;
  if (!poly_len) return false;
  Path64 path;
  path.reserve(poly_len);
  for (size_t i = 0; i < poly_len; ++i)
  {
    int64_t x = *v++, y = *v++;
#ifdef USINGZ
    z_type z = Reinterpret<z_type>(*v++);
    path.push_back(Point64(x, y, z));
#else
    path.push_back(Point64(x, y));
#endif
  }
  PolyPath64* new_owner = owner.AddChild(path);
  for (size_t i = 0; i < child_count; ++i)
    CreatePolyPath64FromCPolyPath(v, *new_owner);
  return true;
}

static bool BuildPolyTree64FromCPolyTree(CPolyTree64 tree, PolyTree64& result)
{
  result.Clear();
  int64_t* v = tree;
  int64_t array_len = *v++, child_count = *v++;
  for (size_t i = 0; i < child_count; ++i)
    if (!CreatePolyPath64FromCPolyPath(v, result)) return false;
  return true;
}

static bool CreatePolyPathDFromCPolyPath(CPolyPathD& v, PolyPathD& owner)
{
  size_t poly_len     = static_cast<size_t>(*v++);
  size_t child_count  = static_cast<size_t>(*v++);
  if (!poly_len) return false;
  PathD path;
  path.reserve(poly_len);
  for (size_t i = 0; i < poly_len; ++i)
  {
    double x = *v++, y = *v++;
#ifdef USINGZ
    z_type z = Reinterpret<z_type>(*v++);
    path.push_back(PointD(x, y, z));
#else
    path.push_back(PointD(x, y));
#endif
  }
  PolyPathD* new_owner = owner.AddChild(path);
  for (size_t i = 0; i < child_count; ++i)
    CreatePolyPathDFromCPolyPath(v, *new_owner);
  return true;
}

static bool BuildPolyTreeDFromCPolyTree(CPolyTreeD tree, PolyTreeD& result)
{
  result.Clear();
  double* v = tree;
  int64_t array_len   = static_cast<int64_t>(*v++);
  int64_t child_count = static_cast<int64_t>(*v++);
  for (size_t i = 0; i < child_count; ++i)
    if (!CreatePolyPathDFromCPolyPath(v, result)) return false;
  return true;
}

TEST(Clipper2Tests, ExportHeader64)
{
  uint8_t None = 0, Intersection = 1, Union = 2, Difference = 3, Xor = 4;
  uint8_t EvenOdd = 0, NonZero = 1, Positive = 2, Negative = 3;
  Paths64 subj, clip, solution;
  //subj.push_back(MakeRandomPoly(600, 400, 25));
  //clip.push_back(MakeRandomPoly(600, 400, 25));
  for (int i = 1; i < 6; ++i)
    subj.push_back(MakePath({ -i*20,-i * 20, i * 20,-i * 20, i * 20,i * 20, -i * 20,i * 20 }));
  clip.push_back(MakePath({ -90,-120,90,-120, 90,120, -90,120 }));
  CPaths64 c_subj_open = nullptr, c_sol = nullptr, c_sol_open = nullptr;
  // Note: while CreateCPaths64 isn't exported in clipper.export.h, it can still
  // be used here because we're simply statically compiling clipper.export.h.
  // Normally clipper.export.h will be compiled into a DLL/so so it can be called
  // by non C++ applications. If CreateCPaths64 was an exported function and it
  // was called by a non C++ application, it would crash that application.
  CPaths64 c_subj = CreateCPathsFromPathsT(subj);
  CPaths64 c_clip = CreateCPathsFromPathsT(clip);
  BooleanOp64(Intersection, EvenOdd, c_subj, c_subj_open, c_clip, c_sol, c_sol_open);
  solution = ConvertCPathsToPathsT(c_sol);
  //clean up !!!
  delete[] c_subj;
  delete[] c_clip;
  DisposeArray64(c_sol);
  DisposeArray64(c_sol_open);
  EXPECT_EQ(solution.size(), 5);
}

TEST(Clipper2Tests, ExportHeaderD)
{
  uint8_t None = 0, Intersection = 1, Union = 2, Difference = 3, Xor = 4;
  uint8_t EvenOdd = 0, NonZero = 1, Positive = 2, Negative = 3;
  PathsD subj, clip, solution;
  //subj.push_back(MakeRandomPolyD(600, 400, 25));
  //clip.push_back(MakeRandomPolyD(600, 400, 25));
  for (int i = 1; i < 6; ++i)
    subj.push_back(MakePathD({ -i * 20,-i * 20, i * 20,-i * 20, i * 20,i * 20, -i * 20,i * 20 }));
  clip.push_back(MakePathD({ -90,-120,90,-120, 90,120, -90,120 }));
  CPathsD c_subj_open = nullptr, c_sol = nullptr, c_sol_open = nullptr;
  // Note: while CreateCPathsD isn't exported in clipper.export.h, it can still
  // be used here because we're simply statically compiling clipper.export.h.
  // Normally clipper.export.h will be compiled into a DLL/so so it can be called
  // by non C++ applications. If CreateCPathsD was an exported function and it
  // was called by a non C++ application, it would crash that application.
  CPathsD c_subj = CreateCPathsFromPathsT(subj);
  CPathsD c_clip = CreateCPathsFromPathsT(clip);
  BooleanOpD(Intersection, EvenOdd, c_subj, c_subj_open, c_clip, c_sol, c_sol_open);
  solution = ConvertCPathsToPathsT(c_sol);
  //clean up !!!
  delete[] c_subj;
  delete[] c_clip;
  DisposeArrayD(c_sol);
  DisposeArrayD(c_sol_open);
  EXPECT_EQ(solution.size(), 5);
}

TEST(Clipper2Tests, ExportHeaderTree64)
{
  uint8_t None = 0, Intersection = 1, Union = 2, Difference = 3, Xor = 4;
  uint8_t EvenOdd = 0, NonZero = 1, Positive = 2, Negative = 3;
  Paths64 subj, clip, solution;
  for (int i = 1; i < 6; ++i)
    subj.push_back(MakePath({ -i * 20,-i * 20, i * 20,-i * 20, i * 20,i * 20, -i * 20,i * 20 }));
  clip.push_back(MakePath({ -90,-120,90,-120, 90,120, -90,120 }));
  CPaths64 c_subj_open = nullptr, c_sol = nullptr, c_sol_open = nullptr;
  // Note: while CreateCPaths64 isn't exported in clipper.export.h, it can still
  // be used here because we're statically compiling clipper.export.h.
  // More likely, clipper.export.h will be compiled into a DLL/so so it can be
  // called by non C++ applications. If CreateCPaths64 was an exported function
  // and it was called by a non C++ application, it would crash that application.
  CPaths64 c_subj = CreateCPathsFromPathsT(subj);
  CPaths64 c_clip = CreateCPathsFromPathsT(clip);
  int64_t* c_sol_tree = nullptr;
  BooleanOp_PolyTree64(Intersection, EvenOdd, c_subj, c_subj_open, c_clip, c_sol_tree, c_sol_open);
  PolyTree64 sol_tree;
  // convert CPolyTree64 to PolyTree64
  BuildPolyTree64FromCPolyTree(c_sol_tree, sol_tree);
  // convert PolyTree64 to Paths64
  solution = PolyTreeToPaths64(sol_tree);
  //clean up !!!
  delete[] c_subj;
  delete[] c_clip;
  DisposeArray64(c_sol_tree);
  DisposeArray64(c_sol_open);

  PolyPath64* pp = &sol_tree;
  for (int i = 0; i < 5; ++i)
  {
    EXPECT_TRUE(pp->Count() == 1); 
    pp = pp->Child(0);
  }
}

TEST(Clipper2Tests, ExportHeaderTreeD)
{
  uint8_t None = 0, Intersection = 1, Union = 2, Difference = 3, Xor = 4;
  uint8_t EvenOdd = 0, NonZero = 1, Positive = 2, Negative = 3;
  PathsD subj, clip, solution;
  for (int i = 1; i < 6; ++i)
    subj.push_back(MakePathD({ -i * 20,-i * 20, i * 20,-i * 20, i * 20,i * 20, -i * 20,i * 20 }));
  clip.push_back(MakePathD({ -90,-120,90,-120, 90,120, -90,120 }));
  CPathsD c_subj_open = nullptr, c_sol = nullptr, c_sol_open = nullptr;
  // Note: while CreateCPathsD isn't exported in clipper.export.h, it can still
  // be used here because we're statically compiling clipper.export.h.
  // More likely, clipper.export.h will be compiled into a DLL/so so it can be
  // called by non C++ applications. If CreateCPathsD was an exported function
  // and it was called by a non C++ application, it would crash that application.
  CPathsD c_subj = CreateCPathsFromPathsT(subj);
  CPathsD c_clip = CreateCPathsFromPathsT(clip);
  static const int precision = 4;
  CPolyPathD c_sol_tree = nullptr;
  BooleanOp_PolyTreeD(Intersection, EvenOdd, c_subj, c_subj_open, c_clip, 
    c_sol_tree, c_sol_open, precision);
  PolyTreeD sol_tree;
  // convert CPolyTreeD to PolyTreeD
  BuildPolyTreeDFromCPolyTree(c_sol_tree, sol_tree);
  // convert PolyTreeD to PathsD
  solution = PolyTreeToPathsD(sol_tree);
  //clean up !!!
  delete[] c_subj;
  delete[] c_clip;
  DisposeArrayD(c_sol_tree);
  DisposeArrayD(c_sol_open);
  PolyPathD* pp = &sol_tree;
  for (int i = 0; i < 5; ++i)
  {
    EXPECT_TRUE(pp->Count() == 1); 
    pp = pp->Child(0);
  }
}

TEST(Clipper2Tests, ExportHeaderInflateReverseSolution)
{
  const uint8_t miter = static_cast<uint8_t>(JoinType::Miter);
  const uint8_t polygon = static_cast<uint8_t>(EndType::Polygon);
  CPaths64 c_square = CreateCPathsFromPathsT(Paths64{ MakePath({ 0,0, 100,0, 100,100, 0,100 }) });
  CPathsD c_squareD = CreateCPathsDFromPathsD(PathsD{ MakePathD({ 0,0, 100,0, 100,100, 0,100 }) });

  for (bool reverse : { false, true })
  {
    const double expected = reverse ? -14400 : 14400;
    // a CPaths array holds its first path two values in
    CPaths64 sol_paths64 = InflatePaths64(c_square, 10, miter, polygon, 2.0, 0.0, reverse);
    CPaths64 sol_path64 = InflatePath64(c_square + 2, 10, miter, polygon, 2.0, 0.0, reverse);
    CPathsD sol_pathsD = InflatePathsD(c_squareD, 10, miter, polygon, 2, 2.0, 0.0, reverse);
    CPathsD sol_pathD = InflatePathD(c_squareD + 2, 10, miter, polygon, 2, 2.0, 0.0, reverse);
    EXPECT_EQ(Area(ConvertCPathsToPathsT(sol_paths64)), expected);
    EXPECT_EQ(Area(ConvertCPathsToPathsT(sol_path64)), expected);
    EXPECT_EQ(Area(ConvertCPathsToPathsT(sol_pathsD)), expected);
    EXPECT_EQ(Area(ConvertCPathsToPathsT(sol_pathD)), expected);
    DisposeArray64(sol_paths64);
    DisposeArray64(sol_path64);
    DisposeArrayD(sol_pathsD);
    DisposeArrayD(sol_pathD);
  }

  delete[] c_square;
  delete[] c_squareD;
}

TEST(Clipper2Tests, ExportHeaderReportsErrors)
{
  const uint8_t ct = static_cast<uint8_t>(ClipType::Union), fr = static_cast<uint8_t>(FillRule::NonZero);
  const CRectD rect{ 0, 0, 20, 20 }, far_rect{ -1e19, 0, 20, 20 };
  CPathsD c_square = CreateCPathsDFromPathsD({ MakePathD({ 0,0, 10,0, 10,10, 0,10 }) });
  CPathsD sol = nullptr, sol_open = nullptr;

  EXPECT_EQ(RectClipD(far_rect, c_square, 0), nullptr);
  EXPECT_EQ(RectClipLinesD(far_rect, c_square, 0), nullptr);

  for (double bad : { 1e19, std::nan("") })
  {
    CPathsD c_bad = CreateCPathsDFromPathsD({ MakePathD({ 0.0,0.0, 10.0,0.0, bad,10.0, 0.0,10.0 }) });
    EXPECT_EQ(BooleanOpD(ct, fr, c_square, nullptr, c_bad, sol, sol_open, 0), -2);
    EXPECT_EQ(BooleanOp_PolyTreeD(ct, fr, c_square, nullptr, c_bad, sol, sol_open, 0), -2);
    EXPECT_EQ(RectClipD(rect, c_bad, 0), nullptr);
    EXPECT_EQ(RectClipLinesD(rect, c_bad, 0), nullptr);
    EXPECT_EQ(InflatePathsD(c_bad, 1, 0, 0, 0), nullptr);
    // a CPathsD array holds its first path two values in
    EXPECT_EQ(InflatePathD(c_bad + 2, 1, 0, 0, 0), nullptr);
    DisposeArrayD(c_bad);
  }

#if GTEST_HAS_EXCEPTIONS
  // a vertex count no vector can hold
  int64_t c_path[2] = { INT64_MAX, 0 };
  EXPECT_EQ(InflatePath64(c_path, 1, 0, 0), nullptr);

  int ec = 0;
  EXPECT_THROW(ScalePath<int64_t>(MakePathD({ 1e19, 0.0 }), 1.0, ec), Clipper2Exception);
  // a negative scale swaps the extremes
  EXPECT_THROW(ScalePaths<int64_t>(PathsD{ MakePathD({ -3e18, 0.0, 0.0, 1.0 }) }, -1.0, ec), Clipper2Exception);
#endif

  DisposeArrayD(c_square);
}
