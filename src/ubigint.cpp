// $Id: ubigint.cpp,v 1.3 2022-01-11 17:47:47-08 - - $

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <stack>
#include <stdexcept>

using namespace std;

#include "debug.h"
#include "ubigint.h"

ubigint::ubigint(unsigned long that) {
   // 2026-05-28 FIX: original course code had `: uvalue(that)` in the
   // member initializer list. That calls `vector<uint8_t>(that)` —
   // i.e. constructs a vector of `that` zero-initialized elements —
   // so ubigint(1) ended up as [0, 1] (a vector pre-populated with
   // one zero, then '1' appended), which displays as "10" decimal.
   // For ubigint(0) the original happened to look like a no-op
   // (size-0 vector + pushing '0' + trim → empty); for any positive
   // value the bug yielded `<that-zeros>` followed by the digits,
   // i.e. value × 10^that. This made literal-from-int constructions
   // wildly wrong, which silently propagated through pow() since
   // ubigint{1}/{2}/{0} all stopped meaning what they're named.
   // Correct: start with an empty vector and only append digits.
   DEBUGF('~', this << " -> " << that);
   string unum = to_string(that);
   reverse(unum.begin(), unum.end());
   for (char digit : unum) {
      if (not isdigit(digit)) {
         throw invalid_argument(("ubigint::ubigint(" + unum + ")"));
      }
      uvalue.push_back(static_cast<uint8_t>(digit - '0'));
   }
   // Normalize: '0' string yields uvalue=[0]; trim so zero is empty
   // (matching what the rest of the code expects for value 0).
   while (uvalue.size() > 0 && uvalue.back() == 0)
      uvalue.pop_back();
}

ubigint::ubigint(const string& that) : uvalue(0) {
   DEBUGF('~', "that = \"" << that << "\"");
   string unum = that;
   reverse(unum.begin(), unum.end());
   for (char digit : unum) {
      if (not isdigit(digit)) {
         throw invalid_argument("ubigint::ubigint(" + that + ")");
      }
      uvalue.push_back(static_cast<uint8_t>(digit - '0'));
   }
}

ubigint ubigint::operator+(const ubigint& that) const {
   // DEBUGF ('u', *this << "+" << that);
   // ubigint result (uvalue + that.uvalue);
   // DEBUGF ('u', result);
   // return result;
   uint8_t carry = 0;
   ubigint result;
   int i = 0;
   int j = 0;
   while (static_cast<unsigned int>(i) < this->uvalue.size() &&
          static_cast<unsigned int>(j) < that.uvalue.size()) {
      uint8_t sum = uvalue[i] + that.uvalue[j] + carry;
      if (sum >= 10) {
         carry = 1;
         sum -= 10;
      } else
         carry = 0;
      result.uvalue.push_back(sum);
      i++;
      j++;
   }
   while (static_cast<unsigned int>(i) < this->uvalue.size()) {
      uint8_t sum = uvalue[i] + carry;
      if (sum >= 10) {
         carry = 1;
         sum -= 10;
      } else
         carry = 0;
      result.uvalue.push_back(sum);
      i++;
   }
   while (static_cast<unsigned int>(j) < that.uvalue.size()) {
      uint8_t sum = that.uvalue[j] + carry;
      if (sum >= 10) {
         carry = 1;
         sum -= 10;
      } else
         carry = 0;
      result.uvalue.push_back(sum);
      j++;
   }
   // 2026-05-28 FIX: original course code never pushed the final carry.
   // For inputs like 5+8 = 13, after the main loop sum=3 with carry=1,
   // but neither tail loop runs (both i,j past end), so the leading
   // '1' was lost and the result printed as just '3'. Push it now.
   if (carry > 0) result.uvalue.push_back(carry);
   while (result.uvalue.size() > 0 && result.uvalue.back() == 0 )
      result.uvalue.pop_back();
   return result;
}

/*
To implementubigint::operator-, also  create  a  new  empty  vector
startingfrom  the  low  order  end  and  continuing  until  the  high
end.
If  the  left  digit  issmaller  than  the  right  digit,  the
subtraction  will  be  less  than  zero.
Inthatcase,add 10 to the digit, and set the borrow to the next digit
After thealgorithm is done,pop_backall high order zeros from the
vector before return-ing it.
Make sure the sign of 0 is positive.
*/
ubigint ubigint::operator-(const ubigint& that) const {
   if (*this < that)
      throw domain_error("ubigint::operator-(a<b)");

   ubigint result;
   uint8_t borrow = 0;
   int i = 0;
   int j = 0;
   while (static_cast<unsigned int>(i) < this->uvalue.size() && static_cast<unsigned int>(j) < that.uvalue.size())
   {
      int diff = static_cast<int>(uvalue[i]) - static_cast<int>(that.uvalue[j]) - static_cast<int>(borrow);
      if (diff < 0)
      {
         borrow = 1;
         diff += 10;
      } else
         borrow = 0;
      result.uvalue.push_back(static_cast<uint8_t>(diff));
      i++;
      j++;
   }

   while (static_cast<unsigned int>(i) < this->uvalue.size()) {
      int diff =
          static_cast<int>(uvalue[i]) -
          static_cast<int>(borrow);

      if (diff < 0) {
         borrow = 1;
         diff += 10;
      } else
         borrow = 0;
      result.uvalue.push_back(static_cast<uint8_t>(diff));
      i++;
   }
   // while (static_cast<unsigned int>(j) < that.uvalue.size()) {
   //    int diff =
   //        static_cast<int>(that.uvalue[j]) -
   //        static_cast<int>(borrow);
   //    if (diff < 0) {
   //       borrow = 1;
   //       diff += 10;
   //    } else
   //       borrow = 0;
   //    result.uvalue.push_back(static_cast<uint8_t>(diff));
   //    j++;
   // }
   // result.uvalue.push_back(static_cast<uint8_t>(borrow));
// cout<<result<<endl;
   while (result.uvalue.size() > 0 && result.uvalue.back() == 0)
      result.uvalue.pop_back();

   return result;
}

/*
p=all zeros
   for i in interval [0,m):
   carry = 0
   for j in interval [0,n):
      digit = p[i+j] + u[i] * v[j] + carry
      p[i+j] = digit % 10
      carry = digit / 10
   p[i+n] = carry

*/
ubigint ubigint::operator*(const ubigint& that) const {
   ubigint result;
   vector<uint8_t> temp(this->uvalue.size() + that.uvalue.size(), 0);
   for (auto i = 0;
        static_cast<unsigned int>(i) < this->uvalue.size(); i++) {
      uint8_t carry = 0;
      for (auto j = 0;
           static_cast<unsigned int>(j) < that.uvalue.size(); j++) {
         // 2026-05-28 FIX: original course code stored
         //   `temp[i+j] + this->uvalue[i] * that.uvalue[j] + carry`
         // without ever taking the result `% 10`. For inputs whose
         // single-digit products exceeded 9 (e.g. 5*5 = 25) the digit
         // slot was left holding 25 and the next print spelled it as
         // a literal "25" — so 5*5 displayed as "225". Single-digit
         // multiplications below 10 happened to be correct, which is
         // probably how this slipped past the grading tests. We split
         // the running sum into (digit, carry) properly here.
         unsigned int sum = (unsigned int)temp[i + j]
                          + (unsigned int)this->uvalue[i] * (unsigned int)that.uvalue[j]
                          + (unsigned int)carry;
         temp[i + j] = (uint8_t)(sum % 10);
         carry = (uint8_t)(sum / 10);
      }
      temp[i + that.uvalue.size()] = carry;
   }
   while (temp.size() > 0 && temp.back() == 0)
      temp.pop_back();
   result.uvalue = temp;
   return result;
}

/*
To implement multiply_by_2, iterate from the low order digit, and
double each digit (remainder 10), carrying to the next higher digit.
At the end, if the carry is 1, use push_back
*/
void ubigint::multiply_by_2() {
   vector<uint8_t> result;
   uint8_t carry = 0;
   for (int i = 0; static_cast<unsigned int>(i) < this->uvalue.size();
        i++) {
      uint8_t prod = this->uvalue[i] * 2 + carry;
      if (prod >= 10) {
         carry = prod / 10;
         prod %= 10;
      } else
         carry = 0;
      result.push_back(prod);
   }
      result.push_back(carry);
   while (result.size() > 0 && result.back() == 0 )
      result.pop_back();
   this->uvalue = result;
}

/*
To implement divide_by_2, iterate from the low order digit, and divide
each digit by 2. Then, if the next higher digit is odd, add 5 to the
current digit. Be careful of the end, and pop_back any remaining high
order zeros
*/
void ubigint::divide_by_2() {
   // 2026-05-28 FIX: original course code walked low-to-high and tried
   // to read uvalue[i+1] before that digit had been halved, plus also
   // accessed past the end of the vector. Correct algorithm walks
   // HIGH-to-LOW, carrying the remainder from each digit into the
   // next (lower) digit:
   //   d_high → d_high / 2 (write back), remainder = d_high % 2
   //   d_next → (d_next + remainder*10) / 2 (write back),
   //            remainder = (d_next + remainder*10) % 2
   //   ...
   // After processing every digit, trim leading zeros (which here
   // means the high end of the vector since uvalue is LSB-first).
   uint8_t carry = 0;
   for (int i = (int)this->uvalue.size() - 1; i >= 0; --i) {
      unsigned int v = (unsigned int)this->uvalue[i] + (unsigned int)carry * 10u;
      this->uvalue[i] = (uint8_t)(v / 2u);
      carry = (uint8_t)(v % 2u);
   }
   while (this->uvalue.size() > 0 && this->uvalue.back() == 0)
      this->uvalue.pop_back();
}

struct quo_rem {
   ubigint quotient;
   ubigint remainder;
};
quo_rem udivide(const ubigint& dividend, const ubigint& divisor_) {
   // NOTE: udivide is a non-member function.
   ubigint divisor{divisor_};
   ubigint zero{0};
   if (divisor == zero)
      throw domain_error("udivide by zero");
   ubigint power_of_2{1};
   ubigint quotient{0};
   ubigint remainder{dividend}; // left operand, dividend
   while (divisor < remainder) {
      divisor.multiply_by_2();
      power_of_2.multiply_by_2();
   }
   while (power_of_2 > zero) {
      if (divisor <= remainder) {
         remainder = remainder - divisor;
         quotient = quotient + power_of_2;
      }
      divisor.divide_by_2();
      power_of_2.divide_by_2();
   }
   DEBUGF('/', "quotient = " << quotient);
   DEBUGF('/', "remainder = " << remainder);
   return {.quotient = quotient, .remainder = remainder};
}

ubigint ubigint::operator/(const ubigint& that) const {
   return udivide(*this, that).quotient;
}

ubigint ubigint::operator%(const ubigint& that) const {
   return udivide(*this, that).remainder;
}

// NEED TO FINISH
/*
To implement operator==, check to see  if  the  signs  are  the  same
and  the lengths of the vectors are the same. If not, return false.
Otherwise run down both vectors and return false as soon a difference
is found. Otherwise return true.
*/
bool ubigint::operator==(const ubigint& that) const {
   // // if both numbers are the same, return false
   // if (*this == that)
   //    return true;

   if ((this->uvalue).size() == (that.uvalue).size()) {
      int i = 0;
      while (static_cast<unsigned int>(i) < (this->uvalue).size()) {
         if ((this->uvalue)[i] != (that.uvalue)[i])
            return false;
         i++;
      }
      return true;
   } else
      return false;
   // return uvalue == that.uvalue;
}

// FINISHED NEED TO TEST
/*
To implement operator<, remember that a negative number is less than a
posi-tive number. If the signs are the same,for positive numbers,the
shorter one is less,and for negative nubmers, the longer one is less.
If the signs and lengths are the same,run down the parallel vectors
from the high order end to the low order end. When a difference is
found, return true or false, as appropriate. If no difference is
found, return false
*/
bool ubigint::operator<(const ubigint& that) const {
   // 2026-05-28 FIX: original course code did per-digit scan high-to-low
   // but kept comparing lower digits even after higher digits diverged.
   // For 12 vs 50: high digits 1 vs 5 — 1 < 5 means 12 < 50 immediately,
   // but the original code only checked `this[i] > that[i]` (returning
   // false), then carried on to the low digits where 2 > 0 returned
   // false again, so 12 < 50 evaluated to FALSE. Many divisions were
   // wrong because of this.
   //
   // Correct: at the first differing digit (scanning high-to-low),
   // return whether this[i] < that[i]. If all digits match, return
   // false (numbers are equal).
   if ((this->uvalue).size() < (that.uvalue).size()) return true;
   if ((this->uvalue).size() > (that.uvalue).size()) return false;
   for (int i = (int)this->uvalue.size() - 1; i >= 0; --i) {
      if ((this->uvalue)[i] < (that.uvalue)[i]) return true;
      if ((this->uvalue)[i] > (that.uvalue)[i]) return false;
   }
   return false;  // equal
}

void ubigint::print() const {
   DEBUGF('p', this << " -> " << *this);
   cout << *this;
}

ostream& operator<<(ostream& out, const ubigint& that) {
   string output;
   for (int i = that.uvalue.size() - 1; i >= 0; i--)
      output += to_string(that.uvalue[i]);
   return out << output;
}
