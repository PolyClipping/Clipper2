#include <gtest/gtest.h>
#include "clipper2/clipper.h"
#include <functional>
#if defined(__unix__) || defined(__APPLE__)
#include <pthread.h>
#endif
using namespace Clipper2Lib;

// Runs work on a 64 KB stack where pthreads exist, so recursion once per level of the input overflows
static void RunOnSmallStack(const std::function<void()>& work)
{
#if defined(__unix__) || defined(__APPLE__)
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  ASSERT_EQ(pthread_attr_setstacksize(&attr, 64 * 1024), 0);
  pthread_t thread;
  auto run = [](void* arg) -> void*
    {
      (*static_cast<const std::function<void()>*>(arg))();
      return nullptr;
    };
  const int started = pthread_create(&thread, &attr, run, const_cast<std::function<void()>*>(&work));
  pthread_attr_destroy(&attr);
  ASSERT_EQ(started, 0);
  pthread_join(thread, nullptr);
#else
  work();
#endif
}

TEST(Clipper2Tests, TestDeepPolyTree)
{
  const size_t levels = 20000;
  size_t paths = 0;
  double area = 0;

  RunOnSmallStack([&]()
    {
      PolyTree64 tree;
      PolyPath64* node = &tree;

      for (size_t i = 0; i < levels; ++i)
        node = node->AddChild(MakePath({ 0, 0, 2, 0, 2, 2 }));

      paths = PolyTreeToPaths64(tree).size();
      area = tree.Area();
    });

  EXPECT_EQ(paths, levels);
  EXPECT_EQ(area, 2.0 * levels);
}

TEST(Clipper2Tests, TestDeepRamerDouglasPeucker)
{
  // every chord from the last kept point leaves the next point farthest, so each split peels off one point
  Path64 path;

  for (int64_t i = 0; i < 4000; ++i)
    path.push_back(Point64(i * 10, (i & 1) ? int64_t(-1000) : int64_t(1000)));

  Path64 simplified;
  RunOnSmallStack([&]() { simplified = RamerDouglasPeucker(path, 1.0); });
  EXPECT_EQ(simplified, path);
}

TEST(Clipper2Tests, TestDeepSplitChain)
{
  // An outline with a row of holes, fractured into one polygon by bridges from hole to hole. Each bridge's horizontal
  // join splits the next hole off the piece the last split left, and the island in the first hole is owned through
  // that whole chain
  const int64_t holes = 1500;
  Path64 fractured = { Point64(-10, 0), Point64(3, 0) };

  for (int64_t i = 0; i < holes; ++i)
  {
    const int64_t x = 10 * i;

    if (i) fractured.push_back(Point64(x + 3, int64_t(0)));

    fractured.push_back(Point64(x + 3, int64_t(2)));
    fractured.push_back(Point64(x + 7, int64_t(2)));
    fractured.push_back(Point64(x + 7, int64_t(0)));
  }

  for (int64_t i = holes - 1; i >= 0; --i)
  {
    const int64_t x = 10 * i;

    if (i != holes - 1) fractured.push_back(Point64(x + 7, int64_t(0)));

    fractured.push_back(Point64(x + 7, int64_t(-2)));
    fractured.push_back(Point64(x + 3, int64_t(-2)));
    fractured.push_back(Point64(x + 3, int64_t(0)));
  }

  fractured.push_back(Point64(int64_t(-10), int64_t(0)));
  fractured.push_back(Point64(int64_t(-10), int64_t(-10)));
  fractured.push_back(Point64(10 * holes, int64_t(-10)));
  fractured.push_back(Point64(10 * holes, int64_t(10)));
  fractured.push_back(Point64(int64_t(-10), int64_t(10)));
  PolyTree64 solution;

  RunOnSmallStack([&]()
    {
      Clipper64 c;
      c.AddSubject({ fractured, MakePath({ 4, -1, 6, -1, 6, 1, 4, 1 }) });
      Paths64 open;
      c.Execute(ClipType::Union, FillRule::NonZero, solution, open);
    });

  ASSERT_EQ(solution.Count(), 1);
  ASSERT_EQ(solution[0]->Count(), static_cast<size_t>(holes));
  EXPECT_EQ(solution[0]->Child(0)->Count(), 1);
}

TEST(Clipper2Tests, TestDeepNesting)
{
  // each pair of rectangles adds two rings around the last ones
  const int64_t count = 2000;
  Paths64 subject;

  for (int64_t k = 0; k < count; ++k)
  {
    subject.push_back(MakePath({ -k, 5 - k, 3 + k, 5 - k, 3 + k, 9 + k, -k, 9 + k }));
    subject.push_back(MakePath({ 4 + k, 2 - k, 6 + k, 2 - k, 6 + k, 4 - k, 4 + k, 4 - k }));
  }

  size_t paths = 0, depth = 0;

  RunOnSmallStack([&]()
    {
      Clipper64 c;
      c.AddSubject(subject);
      PolyTree64 solution;
      Paths64 open;
      c.Execute(ClipType::Union, FillRule::EvenOdd, solution, open);
      paths = PolyTreeToPaths64(solution).size();

      // one ring at each level holds the rest
      for (const PolyPath64* pp = &solution; pp->Count(); ++depth)
      {
        size_t i = 0;

        while (i + 1 < pp->Count() && !pp->Child(i)->Count()) ++i;

        pp = pp->Child(i);
      }
    });

  EXPECT_EQ(paths, static_cast<size_t>(count + 3));
  EXPECT_EQ(depth, static_cast<size_t>(count - 2));
}
