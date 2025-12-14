#pragma once

#include <cstring>

class PatternFinder {
public:
  // 定数定義
  static const int SIZE = 6;
  static const int N = SIZE * 3;
  static const int ON_IDX_MIN = 410;
  static const int ON_IDX_MAX = 412;

  class HistoryIterator {
    const PatternFinder& pf;
    int loc;
    int remaining;  // 残りの要素数
    public:
     HistoryIterator(const PatternFinder& pf);
     // idxHistoryから現在の要素を返す。
     // ただしもう要素が無い場合は-1を返す。
     int next();
  };

private:
  int idxHistory[N];
  int tail;  // 次に書き込む位置
  int count; // 現在格納されている要素数

 public:
  PatternFinder() {
    reset();
  }
  void reset() {
    tail = 0;
    count = 0;
  }
  void append(int newIdx) {
    idxHistory[tail] = newIdx;
    tail = (tail + 1) % N;
    if (count < N) {
      count++;
    }
  }
  HistoryIterator iterator() const {
    return HistoryIterator(*this);
  }
  
  // idxHistoryの内容がパターンに一致するかを返す
  // 最初のSIZE個の値のうち、SIZE-1個が、ON_IDX_MIN以上で、ON_IDX_MAX以下であること
  // 次のSIZE個の値のうち、SIZE-1個が、ON_IDX_MIN未満もしくはON_IDX_MAXより大きいこと
  // 次のSIZE個の値のうち、SIZE-1個が、ON_IDX_MIN以上で、ON_IDX_MAX以下であること
  bool pattern_found() const;
};
