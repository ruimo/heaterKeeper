#include <gtest/gtest.h>

#include "pattern_finder.h"

class PatternFinderTest : public ::testing::Test {
};

// HistoryIteratorのテスト
TEST_F(PatternFinderTest, HistoryIteratorEmptyBuffer) {
  PatternFinder pf;
  
  // 空のバッファでイテレータを作成
  auto it = pf.iterator();
  
  // 要素がないので-1が返される
  EXPECT_EQ(it.next(), -1);
  EXPECT_EQ(it.next(), -1);  // 複数回呼んでも-1
}

TEST_F(PatternFinderTest, HistoryIteratorSingleElement) {
  PatternFinder pf;
  pf.append(42);
  
  auto it = pf.iterator();
  
  // 1つ目の要素が取得できる
  EXPECT_EQ(it.next(), 42);
  // 2つ目以降は-1
  EXPECT_EQ(it.next(), -1);
}

TEST_F(PatternFinderTest, HistoryIteratorMultipleElements) {
  PatternFinder pf;
  
  // 複数の要素を追加
  pf.append(10);
  pf.append(20);
  pf.append(30);
  pf.append(40);
  pf.append(50);
  
  auto it = pf.iterator();
  
  // 古い順に取得できる
  EXPECT_EQ(it.next(), 10);
  EXPECT_EQ(it.next(), 20);
  EXPECT_EQ(it.next(), 30);
  EXPECT_EQ(it.next(), 40);
  EXPECT_EQ(it.next(), 50);
  EXPECT_EQ(it.next(), -1);  // 終端
}

TEST_F(PatternFinderTest, HistoryIteratorFullBuffer) {
  PatternFinder pf;
  
  // バッファを満杯にする
  for (int i = 1; i <= PatternFinder::N; i++) {
    pf.append(i);
  }
  
  auto it = pf.iterator();
  
  // 全要素が古い順に取得できる
  for (int i = 1; i <= PatternFinder::N; i++) {
    EXPECT_EQ(it.next(), i);
  }
  EXPECT_EQ(it.next(), -1);  // 終端
}

TEST_F(PatternFinderTest, HistoryIteratorWithOverflow) {
  PatternFinder pf;
  
  // バッファをオーバーフローさせる
  for (int i = 1; i <= PatternFinder::N + 5; i++) {
    pf.append(i);
  }
  
  auto it = pf.iterator();
  
  // 最新のPatternFinder::N個の要素が古い順に取得できる（6からPatternFinder::N+5まで）
  for (int i = 6; i <= PatternFinder::N + 5; i++) {
    EXPECT_EQ(it.next(), i);
  }
  EXPECT_EQ(it.next(), -1);  // 終端
}

TEST_F(PatternFinderTest, HistoryIteratorAfterReset) {
  PatternFinder pf;
  
  // 要素を追加してからリセット
  pf.append(100);
  pf.append(200);
  pf.reset();
  
  auto it = pf.iterator();
  
  // リセット後は要素がない
  EXPECT_EQ(it.next(), -1);
  
  // リセット後に新しい要素を追加
  pf.append(1);
  pf.append(2);
  pf.append(3);
  
  auto it2 = pf.iterator();
  
  // 新しい要素が取得できる
  EXPECT_EQ(it2.next(), 1);
  EXPECT_EQ(it2.next(), 2);
  EXPECT_EQ(it2.next(), 3);
  EXPECT_EQ(it2.next(), -1);
}

TEST_F(PatternFinderTest, HistoryIteratorMultipleIterators) {
  PatternFinder pf;
  
  // 要素を追加
  pf.append(10);
  pf.append(20);
  pf.append(30);
  
  // 複数のイテレータを作成
  auto it1 = pf.iterator();
  auto it2 = pf.iterator();
  
  // 両方のイテレータが独立して動作する
  EXPECT_EQ(it1.next(), 10);
  EXPECT_EQ(it2.next(), 10);
  EXPECT_EQ(it1.next(), 20);
  EXPECT_EQ(it2.next(), 20);
  EXPECT_EQ(it1.next(), 30);
  EXPECT_EQ(it2.next(), 30);
  EXPECT_EQ(it1.next(), -1);
  EXPECT_EQ(it2.next(), -1);
}

TEST_F(PatternFinderTest, HistoryIteratorWithNegativeValues) {
  PatternFinder pf;
  
  // 負の値を含む要素を追加
  pf.append(-10);
  pf.append(0);
  pf.append(-20);
  pf.append(30);
  
  auto it = pf.iterator();
  
  // 負の値も正しく取得できる
  EXPECT_EQ(it.next(), -10);
  EXPECT_EQ(it.next(), 0);
  EXPECT_EQ(it.next(), -20);
  EXPECT_EQ(it.next(), 30);
  EXPECT_EQ(it.next(), -1);
}

TEST_F(PatternFinderTest, HistoryIteratorRingBufferWraparound) {
  PatternFinder pf;
  
  // リングバッファが折り返す状況を作る
  // まずPatternFinder::N-2個の要素を追加
  for (int i = 1; i <= PatternFinder::N - 2; i++) {
    pf.append(i);
  }
  
  // さらに5個追加してリングバッファを折り返させる
  for (int i = PatternFinder::N - 1; i <= PatternFinder::N + 3; i++) {
    pf.append(i);
  }
  
  auto it = pf.iterator();
  
  // 最新のPatternFinder::N個の要素が正しい順序で取得できる
  for (int i = 4; i <= PatternFinder::N + 3; i++) {
    EXPECT_EQ(it.next(), i);
  }
  EXPECT_EQ(it.next(), -1);
}

// pattern_found()のテスト
TEST_F(PatternFinderTest, PatternFoundNotEnoughData) {
  PatternFinder pf;
  
  // データが不足している場合はfalse
  EXPECT_FALSE(pf.pattern_found());
  
  // PatternFinder::N-1個追加してもまだfalse
  for (int i = 0; i < PatternFinder::N - 1; i++) {
    pf.append(411);
  }
  EXPECT_FALSE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundValidPattern) {
  PatternFinder pf;
  
  // 第1セグメント: 6個すべてON範囲内(410-412)
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(411);
  }
  
  // 第2セグメント: 6個すべてON範囲外
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(100);
  }
  
  // 第3セグメント: 6個すべてON範囲内(410-412)
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(412);
  }
  
  // パターンが一致するのでtrue
  EXPECT_TRUE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundMinimumMatch) {
  PatternFinder pf;
  
  // 第1セグメント: PatternFinder::SIZE-1個(5個)がON範囲内、1個が範囲外
  for (int i = 0; i < PatternFinder::SIZE - 1; i++) {
    pf.append(410);
  }
  pf.append(100);  // 1個だけ範囲外
  
  // 第2セグメント: PatternFinder::SIZE-1個(5個)がON範囲外、1個が範囲内
  for (int i = 0; i < PatternFinder::SIZE - 1; i++) {
    pf.append(100);
  }
  pf.append(411);  // 1個だけ範囲内
  
  // 第3セグメント: PatternFinder::SIZE-1個(5個)がON範囲内、1個が範囲外
  for (int i = 0; i < PatternFinder::SIZE - 1; i++) {
    pf.append(412);
  }
  pf.append(500);  // 1個だけ範囲外
  
  // 最小条件を満たすのでtrue
  EXPECT_TRUE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundFirstSegmentFail) {
  PatternFinder pf;
  
  // 第1セグメント: PatternFinder::SIZE-2個(4個)しかON範囲内にない（不足）
  for (int i = 0; i < PatternFinder::SIZE - 2; i++) {
    pf.append(411);
  }
  pf.append(100);
  pf.append(200);
  
  // 第2セグメント: 正常
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(100);
  }
  
  // 第3セグメント: 正常
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(411);
  }
  
  // 第1セグメントが条件を満たさないのでfalse
  EXPECT_FALSE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundSecondSegmentFail) {
  PatternFinder pf;
  
  // 第1セグメント: 正常
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(411);
  }
  
  // 第2セグメント: PatternFinder::SIZE-2個(4個)しかON範囲外にない（不足）
  for (int i = 0; i < PatternFinder::SIZE - 2; i++) {
    pf.append(100);
  }
  pf.append(411);
  pf.append(412);
  
  // 第3セグメント: 正常
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(411);
  }
  
  // 第2セグメントが条件を満たさないのでfalse
  EXPECT_FALSE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundThirdSegmentFail) {
  PatternFinder pf;
  
  // 第1セグメント: 正常
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(411);
  }
  
  // 第2セグメント: 正常
  for (int i = 0; i < PatternFinder::SIZE; i++) {
    pf.append(100);
  }
  
  // 第3セグメント: PatternFinder::SIZE-2個(4個)しかON範囲内にない（不足）
  for (int i = 0; i < PatternFinder::SIZE - 2; i++) {
    pf.append(411);
  }
  pf.append(100);
  pf.append(200);
  
  // 第3セグメントが条件を満たさないのでfalse
  EXPECT_FALSE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundBoundaryValues) {
  PatternFinder pf;
  
  // 第1セグメント: 境界値を使用(410, 412)
  pf.append(410);
  pf.append(411);
  pf.append(412);
  pf.append(410);
  pf.append(411);
  pf.append(412);
  
  // 第2セグメント: 境界値の外側(409, 413)
  pf.append(409);
  pf.append(413);
  pf.append(0);
  pf.append(1000);
  pf.append(409);
  pf.append(413);
  
  // 第3セグメント: 境界値を使用
  pf.append(410);
  pf.append(410);
  pf.append(412);
  pf.append(412);
  pf.append(411);
  pf.append(411);
  
  // パターンが一致するのでtrue
  EXPECT_TRUE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundAfterReset) {
  PatternFinder pf;
  
  // 正常なパターンを追加
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(411);
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(100);
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(411);
  
  EXPECT_TRUE(pf.pattern_found());
  
  // リセット後はfalse
  pf.reset();
  EXPECT_FALSE(pf.pattern_found());
  
  // 再度正常なパターンを追加
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(410);
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(500);
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(412);
  
  EXPECT_TRUE(pf.pattern_found());
}

TEST_F(PatternFinderTest, PatternFoundWithOverflow) {
  PatternFinder pf;
  
  // 古いデータを追加（これらは上書きされる）
  for (int i = 0; i < 10; i++) {
    pf.append(999);
  }
  
  // 正常なパターンを追加（最新のPatternFinder::N個）
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(411);
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(100);
  for (int i = 0; i < PatternFinder::SIZE; i++) pf.append(411);
  
  // 最新のPatternFinder::N個がパターンに一致するのでtrue
  EXPECT_TRUE(pf.pattern_found());
}

// Made with Bob
