#include "hpfp.h"
#include <stdlib.h>


hpfp get_SignBit(hpfp x)
{
    return (x >> 15) & 0x0001;
}

hpfp get_ExpBits(hpfp x)
{
    return (x >> 10) & 0x001F;
}

hpfp get_FracBits(hpfp x)
{
    return x & 0x03FF;
}



hpfp int_converter(int input){

    int sign = 0;
    int exp = 0;
    int frac = 0;

    if(input == 0) {return 0x0000; }

    if(input < 0)
    {
        sign = 1;
        input = - input;
    }
    else 
    {
        sign = 0;
    }


    int temp = input;
    int E = 0; 
    do
    {
        
        temp = temp>>1;
        E += 1;

    } while (temp > 1);

    exp = E + 15; 
    // 오버플로우는 무한대
    if(exp >= 31) 
    {
        if(sign == 0) {return 0x7C00;}
        else if(sign == 1) {return 0xFC00;}
    }


    int frac_temp = input ^ (1 << E);

    if(E <= 10)
    {
        frac = frac_temp<<(10-E);
    }
    else if(E > 10)
    {
        frac = frac_temp>>(E-10);
    }


    int result = (sign<<15) | (exp<<10) | frac;
    return result; 
}





int hpfp_to_int_converter(hpfp input){

    int sign = get_SignBit(input);
    int exp = get_ExpBits(input);
    int frac = get_FracBits(input);

    //무한대랑 NaN처리
    if(exp == 31)
    {
        if(frac != 0) {return 0x80000000;}
        else if(frac == 0) 
        {
            if(sign == 0 ) {return 0x7FFFFFFF;}
            if(sign == 1 ) {return 0x80000000;}
        }
    }

    int E = exp - 15;
    if(E < 0) {return 0;}
    else 
    {
        int result = (1 << 10) | frac;
        if(E>10) {result = result<<(E-10);}
        else if(E<=10) {result = result>>(10-E);}

        if(sign == 1) {return -result; }
        else {return result; }

    }
}








hpfp float_converter(float input){

    unsigned int float_bits = *(unsigned int*)&input; // 포인터 캐스팅
    
    int sign = float_bits >> 31;
    int exp32 = (float_bits >> 23) & 0xFF;
    int frac32 = float_bits & 0x7FFFFF;

    if((exp32 == 0)&& (frac32 == 0))
    {
        return sign<<15;
    }
    //무한대랑 NaN
     if(exp32 == 255)
    {
        if(frac32 == 0) 
        {
            if(sign == 0) { return 0x7C00; } 
            else { return 0xFC00; }          
        }
        else 
        {
            return 0x7E00; 
        }
    }

    int E = exp32 - 127;
    int exp16 = E + 15;

    if(exp16 >= 31)
    {
        if(sign == 0) {return 0x7C00; }
        else if(sign == 1) {return 0xFC00; }
    }  

    int frac16 = frac32 >> 13;

    if(exp16 <= 0)
    {
        exp16=0;
        frac16=0;
    }

    hpfp result = (sign << 15) | (exp16 << 10) | (frac16 & 0x03FF);
    return result;

}



float hpfp_to_float_converter(hpfp input){

    int sign = get_SignBit(input);
    int exp16 = get_ExpBits(input);
    int frac16 = get_FracBits(input);

    int exp32;
    int frac32;

    //무한대랑 Nan
    if(exp16 == 31)
    {
        if(frac16 == 0)
        {
            exp32 = 255;
            frac32 = 0;
        } 
        else
        {
            exp32 = 255;
            frac32 = frac16<<13;
        } 
    }
    //denormalized
    else if(exp16 == 0)
    {
        if(frac16 == 0)
        {
            exp32 = 0;
            frac32 = 0;
        } 
        else
        {
            int E = -14;
            
            while((frac16 & 0x0400) == 0)
            {
                frac16 = frac16 << 1;
                E = E - 1;
            }
            frac16 = frac16 & 0x03FF;

            exp32 = E + 127;
            frac32 = frac16 << 13;
        } 
    }

    else if(exp16 >= 1 && exp16 <= 30)
    {
        exp32 = exp16 - 15 + 127 ;
        frac32 = frac16<<13;
    }

    unsigned int result_bits = (sign << 31) | (exp32 << 23) | frac32;
    float result = *(float*)&result_bits; //포인터 캐스팅

    return result;

}





hpfp addition_function(hpfp a, hpfp b) {
    
    int sa = get_SignBit(a);
    int ea = get_ExpBits(a);
    int fa = get_FracBits(a);

    int sb = get_SignBit(b);
    int eb = get_ExpBits(b);
    int fb = get_FracBits(b);

    
    // 무한대랑 Nan
    if ((ea == 31 && fa != 0) || (eb == 31 && fb != 0)) 
    {

        return 0x7E00; // 지침서의 Canonical NaN
    }

    int is_inf_a = (ea == 31 && fa == 0);
    int is_inf_b = (eb == 31 && fb == 0);

    if (is_inf_a && is_inf_b) 
    {
        if (sa == sb) 
        {
            
            if (sa == 0) return 0x7BFF; 
            else return 0xFBFF;         
        } else 
        {
            
            return 0x7E00;
        }
    } else if (is_inf_a) 
    {
       
        if (sa == 0) return 0x7BFF;
        else return 0xFBFF;
    } else if (is_inf_b) 
    {
        
        if (sb == 0) return 0x7BFF;
        else return 0xFBFF;
    }

    
    int is_zero_a = (ea == 0 && fa == 0);
    int is_zero_b = (eb == 0 && fb == 0);

    if (is_zero_a && is_zero_b) 
    {
        
        if (sa == 1 && sb == 1) return 0x8000; 
        else return 0x0000;                    
    } 
    else if (is_zero_a) 
    {

       
        return b;
    } 
    else if (is_zero_b) 
    {
        
        return a;
    }

    int Ea;
    unsigned int sigA;
    if(ea == 0) 
    {
        Ea = -14;
        sigA = fa;
    }
    else if(ea >= 1 )
    {
        Ea = ea - 15;
        sigA = (1<<10) | fa;
    }
    
    int Eb;
    unsigned int sigB;
    if(eb == 0) 
    {
        Eb = -14;
        sigB = fb;
    }
    else if(eb >= 1 )
    {
        Eb = eb - 15;
        sigB = (1<<10) | fb;
    }



    unsigned long long valA = (unsigned long long)sigA << 40;
    unsigned long long valB = (unsigned long long)sigB << 40;

    int E_ref = (Ea) > (Eb) ? (Ea) : (Eb);
    int diff = abs(Ea - Eb);
    
    if(E_ref == Ea)
    {
        valB = valB >> diff;
    }
    else if(E_ref == Eb)
    {
        valA = valA >> diff;
    }

    

    long long signed_A = (sa == 1) ? -(long long)valA : (long long)valA;
    long long signed_B = (sb == 1) ? -(long long)valB : (long long)valB;
    
    long long sum = signed_A + signed_B;
    if(sum == 0) return 0x0000;

    int rSign = 0;
    unsigned long long mag = 0; 
    
    if(sum < 0) 
    {
        rSign = 1;
        mag = -sum;
    } else 
    {
        rSign = 0;
        mag = sum;
    }

    int pos = 63;
    while( ((mag & (1ULL << pos)) == 0) && (pos > 0) )
    {
        pos--;
    }

    
    int rE = E_ref + (pos - 50); 

    
    unsigned int frac_r = 0;
    int shift_amt = pos - 10; 

    frac_r = (mag >> shift_amt) & 0x3FF;

    unsigned long long discarded_mask = (1ULL << shift_amt) - 1;
    unsigned long long discarded_bits = mag & discarded_mask;

    if ((discarded_bits != 0) && ((frac_r & 1) == 0)) 
    {
        frac_r = frac_r | 1; 
    }


    int rExp = rE + 15;

    if(rExp >= 31) 
    {
        if (rSign == 0) {return 0x7BFF; }
        else if(rSign == 1) {return 0xFBFF;}
    }
    if (rExp <= 0) 
    {
        int move = 1 - rExp; 
        
        if (move >= 11) 
        {
                frac_r = 1;
        } 
        else 
        {
            unsigned int underflow_mask = (1 << move) - 1;
            unsigned int underflow_bits = frac_r & underflow_mask;
            
            frac_r = frac_r >> move;
            
            if ((underflow_bits != 0) && ((frac_r & 1) == 0)) 
            {
                frac_r = frac_r | 1;
            }
        }
         rExp = 0; 
    }   

    hpfp result = (rSign << 15) | (rExp << 10) | (frac_r & 0x3FF);
    return result;
}




hpfp multiply_function(hpfp a, hpfp b) {
    
    int sa = get_SignBit(a);
    int ea = get_ExpBits(a);
    int fa = get_FracBits(a);

    int sb = get_SignBit(b);
    int eb = get_ExpBits(b);
    int fb = get_FracBits(b);


    int rSign = sa ^ sb;

    int is_nan_a = (ea == 31 && fa != 0);
    int is_nan_b = (eb == 31 && fb != 0);
    int is_inf_a = (ea == 31 && fa == 0);
    int is_inf_b = (eb == 31 && fb == 0);
    int is_zero_a = (ea == 0 && fa == 0);
    int is_zero_b = (eb == 0 && fb == 0);

    if (is_nan_a || is_nan_b) return 0x7E00; 
    
    if ((is_inf_a && is_zero_b) || (is_zero_a && is_inf_b)) {
        return 0x7E00; 
    }
    
    if (is_inf_a || is_inf_b) {
        if (rSign == 0) return 0x7BFF; 
        else return 0xFBFF;            
    }
    
    if (is_zero_a || is_zero_b) {
        if (rSign == 0) return 0x0000;
        else return 0x8000;
    }

    
    int Ea; unsigned int sigA;
    if(ea == 0) 
    {
        Ea = -14;
        sigA = fa;
    }
    else if(ea >= 1 )
    {
        Ea = ea - 15;
        sigA = (1<<10) | fa;
    }
    
    int Eb; unsigned int sigB;
    if(eb == 0) 
    {
        Eb = -14;
        sigB = fb;
    }
    else if(eb >= 1 )
    {
        Eb = eb - 15;
        sigB = (1<<10) | fb;
    }

   
    unsigned long long mag = (unsigned long long)sigA * sigB;
    mag = mag << 20;

    
    int pos = 63;
    while( ((mag & (1ULL << pos)) == 0) && (pos > 0) )
    {
        pos--;
    }
 
    int rE = Ea + Eb + (pos - 40); 


    unsigned int frac_r = 0;
    int shift_amt = pos - 10; 

    frac_r = (mag >> shift_amt) & 0x3FF;

    unsigned long long discarded_mask = (1ULL << shift_amt) - 1;
    unsigned long long discarded_bits = mag & discarded_mask;
    if ((discarded_bits != 0) && ((frac_r & 1) == 0)) 
    {
        frac_r = frac_r | 1; 
    }


    int rExp = rE + 15;

    if(rExp >= 31) 
    {
        if (rSign == 0) {return 0x7BFF; }
        else if(rSign == 1) {return 0xFBFF;}
    }
    if (rExp <= 0) 
    {
        int move = 1 - rExp; 
        
        if (move >= 11) 
        {
                frac_r = 1;
        } 
        else 
        {
            unsigned int underflow_mask = (1 << move) - 1;
            unsigned int underflow_bits = frac_r & underflow_mask;
            
            
            frac_r = frac_r >> move;
            
            
            if ((underflow_bits != 0) && ((frac_r & 1) == 0)) 
            {
                frac_r = frac_r | 1;
            }
        }
         rExp = 0; 
    }   


    hpfp result = (rSign << 15) | (rExp << 10) | (frac_r & 0x3FF);
    return result;
}



char* comparison_function(hpfp a, hpfp b){

    int a_NanFlag = 0;
    int b_NanFlag = 0;
    int a_ZeroFlag = 0;
    int b_ZeroFlag = 0;

    if( (get_ExpBits(a) == 31 ) && (get_FracBits(a) !=0) ){ a_NanFlag = 1;}
    if( (get_ExpBits(b) == 31 ) && (get_FracBits(b) !=0) ){b_NanFlag = 1;}

    if( (get_ExpBits(a) == 0 ) && (get_FracBits(a) ==0) ){ a_ZeroFlag = 1;}
    if( (get_ExpBits(b) == 0 ) && (get_FracBits(b) ==0) ){b_ZeroFlag = 1;}


    if(a_NanFlag == 1 && b_NanFlag ==1 ){   return "=";     }
    else if(a_NanFlag == 1 && b_NanFlag != 1){ return ">";  }
    else if(a_NanFlag != 1 && b_NanFlag == 1){ return "<";  }
    else if(a_ZeroFlag ==1 && b_ZeroFlag==1){ return "=";  }
    else if((get_SignBit(a) == get_SignBit(b)))
    {
        int A = a & 0x7FFF;
        int B = b & 0x7FFF;

        if (A == B) return "=";

        if(get_SignBit(a) == 0) {
            if(A > B) {return ">";} 
            else if(A < B) { return "<"; }
        }
         if(get_SignBit(a) == 1) {
            if(A > B) {return "<";} 
            else if(A < B) { return ">"; }
        }
    }
    else if(get_SignBit(a) < get_SignBit(b)) {return ">"; }
    else {return "<"; }
}



float float_flipper(float input){

    hpfp h = float_converter(input);
    h = ~h & 0xFFFF;
    
    return hpfp_to_float_converter(h);
}



char* hpfp_to_bits_converter(hpfp result){

    char* str = (char*)malloc(sizeof(char) * 17);

    for(int i = 0 ; i<16; i++)
    {
        if((result & 0x0001) == 1)
        {
            str[15-i] = '1';
        }
        else
        {
            str[15-i] = '0';
        }

        result = result>>1;
    }
    str[16] = '\0';
    
    return str;
}
