// $Id: bigint.cpp,v 1.2 2021-12-28 14:11:26-08 - - $

#include <cstdlib>
#include <exception>
#include <stack>
#include <stdexcept>
using namespace std;

#include "bigint.h"

bigint::bigint(long that) : uvalue(that), is_negative(that < 0) {
   DEBUGF('~', this << " -> " << uvalue);
}

bigint::bigint(const ubigint& uvalue_, bool is_negative_)
    : uvalue(uvalue_), is_negative(is_negative_) {}

bigint::bigint(const string& that) {
   is_negative = that.size() > 0 and that[0] == '_';
   uvalue = ubigint(that.substr(is_negative ? 1 : 0));
}

bigint bigint::operator+() const { return *this; }

bigint bigint::operator-() const { return {uvalue, not is_negative}; }

// FINISHED NEED TO TEST
/*
For bigint::operator+,check the signs.
   (1) If the signs are the same :
      - Callubigint::operator+ with the unsigned numbers.
      - The sign of the result is the sign of either number.
   (2) If the signs are different :
      - Callubigint::operator-with the larger number as its left
number.
      - The sign of the result is the sign of the larger number.
*/
bigint bigint::operator+(const bigint& that) const {
   /*
   +++ => +++
   -+- => -(+++)
   ++- => +-+
   -++ => -(+-+)
   */
   ubigint result;
   // if the signs are the same
   if ((!(this->is_negative) && !(that.is_negative)) ||
       (this->is_negative && that.is_negative)) {
      result = this->uvalue + that.uvalue;
      return bigint(result, this->is_negative);
   }

   // if the signs are different
   // ((this->is_negative && !(that.is_negative))
   // || (!(this->is_negative) && that.is_negative))
   else {
      // if this > that, result will be negative
      if (this->uvalue > that.uvalue) {
         result = this->uvalue - that.uvalue;
         return bigint(result, this->is_negative);
      }
      // if this < that, result will be positive
      else {
         result = that.uvalue - this->uvalue;
         return bigint(result, that.is_negative);
      }
   }
}

// FINISHED NEED TO TEST
/*
Theoperatorbigint::operator-,checkthe signs.
   (1)  If the signs are different :
      - Callubigint::operator+ with the unsigned numbers.
      - The sign of the result is the sign of the left number.
   (2)  If the signs are the same :
      - Callubigint::operator- with the larger number as its left
number.
      - If the left number is larger,the sign of the result is the
      - Else the the result has the opposite of the sign of the right
*/

bigint bigint::operator-(const bigint& that) const {
   ubigint result;

   if (is_negative == that.is_negative) {
      if (this->uvalue < that.uvalue) {
         result = that.uvalue - this->uvalue;
         return bigint(result, !(this->is_negative));
      } else {
         result = this->uvalue - that.uvalue;
         return bigint(result, this->is_negative);
      }
   }

   else {
      result = this->uvalue + that.uvalue;
      return bigint(result, this->is_negative);
   }
}

// FINISHED NEED TO TEST
/*
 Implement function bigint::operator*,which uses  the  rule
 of  signs  to  determine  the  result.
 The  number  crunching  is  delegated  to ubigint::operator*,
 which produces the unsigned result.
*/
bigint bigint::operator*(const bigint& that) const {
   ubigint result;
   // if the signs are the same, the result is positive
   if ((this->is_negative && that.is_negative) ||
       (!(this->is_negative) && !(that.is_negative))) {
      result = this->uvalue * that.uvalue;
      return bigint(result, false);
   }

   // if the signs are different, the result negative
   else {
      result = this->uvalue * that.uvalue;
      return bigint(result, true);
   }
}

// FINISHED NEED TO TEST
bigint bigint::operator/(const bigint& that) const {
   ubigint result;
   // if the signs are the same, the result is positive
   if ((this->is_negative && that.is_negative) ||
       (!(this->is_negative) && !(that.is_negative))) {
      result = this->uvalue / that.uvalue;
      return bigint(result, false);
   }

   // if the signs are different, the result negative
   else {
      result = this->uvalue / that.uvalue;
      return bigint(result, true);
   }
}

// FINISHED NEED TO TEST
bigint bigint::operator%(const bigint& that) const {
   /*
   +%+ => +
   -%+ => -
   +%- => +
   -%- => -
   */
   ubigint result = this->uvalue % that.uvalue;
   return bigint(result, this->is_negative);
}

// FINISHED NEED TO TEST
bool bigint::operator==(const bigint& that) const {
   return is_negative == that.is_negative and uvalue == that.uvalue;
}

// NEED TO FINISH
/*
To implement operator<, remember that a negative number is less than a
positive number. If the signs are the same,for positive numbers, the
shorter one is less,and for negative nubmers, the longer one is less.
If the signs and lengths are the same, run down the parallel vectors
from the high order end to the low order end. When a difference is
found, return true or false, as appropriate. If no difference is
found, return false
*/
bool bigint::operator<(const bigint& that) const {
   if (is_negative != that.is_negative)
      return is_negative;
   return is_negative ? uvalue > that.uvalue  // if negative
                      : uvalue < that.uvalue; // if positive
}

void bigint::print() const {
   DEBUGF('p', this << " -> " << *this);
   if (is_negative)
      cout << "-";
   uvalue.print();
}

// NEED TO MODIFY TO PRINT ON ONE LINE
ostream& operator<<(ostream& out, const bigint& that) {
   return out << "bigint(" << (that.is_negative ? "-" : "+") << ","
              << that.uvalue << ")";
}
