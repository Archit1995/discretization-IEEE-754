#include <iostream>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include<cstring>

struct Rational {
    int64_t numerator;
    int64_t denominator;
    
    Rational(int64_t num = 0, int64_t denom = 1) 
        : numerator(num), denominator(denom) {}
};

// Compute GCD using Euclidean algorithm
int64_t gcd(int64_t a, int64_t b) {
    a = std::abs(a);
    b = std::abs(b);
    while (b != 0) {
        int64_t temp = b;
        b = a % b;
        a = temp;
    }
    return a;
}

// Reduce rational to lowest terms
void reduce(Rational& r) {
    if (r.denominator == 0) return;
    
    int64_t g = gcd(r.numerator, r.denominator);
    r.numerator /= g;
    r.denominator /= g;
    
    // Keep denominator positive
    if (r.denominator < 0) {
        r.numerator = -r.numerator;
        r.denominator = -r.denominator;
    }
}

Rational doubleToRational(double value) {
    // Handle special cases
    if (std::isnan(value)) {
        std::cerr << "Warning: NaN cannot be represented as rational" << std::endl;
        return Rational(0, 0);
    }
    if (std::isinf(value)) {
        std::cerr << "Warning: Infinity cannot be represented as rational" << std::endl;
        return Rational(value > 0 ? 1 : -1, 0);
    }
    if (value == 0.0) {
        return Rational(0, 1);
    }
    
    // Extract bit representation
    uint64_t bits;
    std::memcpy(&bits, &value, sizeof(value));
    
    // Extract components
    uint64_t sign = (bits >> 63) & 0x1;
    uint64_t exponent = (bits >> 52) & 0x7FF;
    uint64_t fraction = bits & 0xFFFFFFFFFFFFF;  // 52 bits
    
    int64_t numerator;
    int64_t denominator;
    
    if (exponent == 0) {
        // Subnormal number: (-1)^sign * (0 + fraction/2^52) * 2^(-1022)
        // = (-1)^sign * fraction / 2^1074
        numerator = fraction;
        denominator = 1;
        // We need to divide by 2^1074, but we'll represent as fraction/2^1074
        // For practical computation, we'll shift as much as possible
        
        // Find how many factors of 2 we can remove from numerator
        int shifts = 0;
        while (shifts < 1074 && (numerator & 1) == 0) {
            numerator >>= 1;
            shifts++;
        }
        
        // Remaining power of 2 goes in denominator
        int remaining_power = 1074 - shifts;
        if (remaining_power <= 63) {
            denominator = 1LL << remaining_power;
        } else {
            // Power too large for int64_t - keep as is and will reduce later
            std::cerr << "Warning: Denominator power exceeds 63 bits" << std::endl;
            denominator = 1LL << 63;  // Approximation
        }
    } else {
        // Normal number: (-1)^sign * (1 + fraction/2^52) * 2^(exponent - 1023)
        // = (-1)^sign * (2^52 + fraction) * 2^(exponent - 1023 - 52)
        // = (-1)^sign * (2^52 + fraction) * 2^(exponent - 1075)
        
        numerator = (1LL << 52) | fraction;  // 2^52 + fraction
        int power = (int)exponent - 1075;
        
        if (power >= 0) {
            // Positive power: multiply numerator
            if (power <= 63 - 52) {  // Check for overflow
                numerator <<= power;
                denominator = 1;
            } else {
                // Would overflow - leave as fraction
                denominator = 1;
                std::cerr << "Warning: Numerator would overflow" << std::endl;
            }
        } else {
            // Negative power: put in denominator as 2^|power|
            power = -power;
            denominator = 1;
            
            // Find factors of 2 in numerator to cancel with denominator
            int shifts = 0;
            while (shifts < power && (numerator & 1) == 0) {
                numerator >>= 1;
                shifts++;
            }
            
            // Remaining power goes in denominator
            int remaining_power = power - shifts;
            if (remaining_power <= 63) {
                denominator = 1LL << remaining_power;
            } else {
                std::cerr << "Warning: Denominator power exceeds 63 bits" << std::endl;
                denominator = 1LL << 63;
            }
        }
    }
    
    // Apply sign
    if (sign) {
        numerator = -numerator;
    }
    
    Rational result(numerator, denominator);
    reduce(result);
    return result;
}

int main() {
    // Test cases
    double test_values[] = {
        0.5,      // 1/2
        0.25,     // 1/4
        0.1,      // Not exactly representable
        1.5,      // 3/2
        -2.75,    // -11/4
        3.14159,
        0.0,
        1.0,
        -1.0
    };
    
    std::cout << "Double to Rational Conversion:\n" << std::endl;
    std::cout.precision(17);
    
    for (double val : test_values) {
        Rational r = doubleToRational(val);
        std::cout << "Value: " << val << std::endl;
        std::cout << "Rational: " << r.numerator << "/" << r.denominator << std::endl;
        std::cout << "Decimal check: " << (double)r.numerator / r.denominator << std::endl;
        std::cout << std::endl;
    }
    
    return 0;
}