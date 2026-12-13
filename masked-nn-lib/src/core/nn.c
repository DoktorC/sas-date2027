#include "nn.h"

#ifdef MEASURE_CONV_TIMINGS
#include "hal.h"
#include "stm32f3xx.h"

# ifndef MAX_CONV_CALLS
# error "MAX_CONV_CALLS undefined"
# endif

volatile uint32_t conv_idx = 0;
volatile uint32_t conv_start_times[MAX_CONV_CALLS] = {0};
volatile uint32_t conv_end_times[MAX_CONV_CALLS] = {0};
#endif

#ifdef Ty
#undef Ty
#endif
#define Ty double
#include "nn_templates.c"

#ifdef Ty
#undef Ty
#endif
#define Ty fixed_point_t
#include "nn_templates.c"

#ifdef Ty
#undef Ty
#endif
#define Ty share
#include "nn_templates.c"

#define NUM_MASKS 100

/*
int error_cnt = 0;
int PRNG_ON = 0;
int REUSE_ON = 0;
int PROFILE_RND = 0;
int num_masks;
int pmulc = 0;
int paddc = 0;
int pxorc = 0;
int pandc = 0;
int prshc = 0;
int pcmpc = 0;
int pnegc = 0;
int rnd_cnt = 0;
int L=0;
ring_t masks[NUM_MASKS];
void set_PROFILE_RNDCNT_ON()  {PROFILE_RND = 1;}
void set_PROFILE_RNDCNT_OFF() {PROFILE_RND = 0;}
void print_primop_cnt(){
	printf("PADD:%d\t",paddc);
	printf("PMUL:%d\t",pmulc);
	printf("PXOR:%d\t",pxorc);
	printf("PLSH:%d\t",prshc);
	printf("PAND:%d\t",pandc);
	printf("PCMP:%d\t",pcmpc);
	printf("PNEG:%d\t",pnegc);
	
}
void reset_primop_cnt(){
	paddc = 0;
	pmulc = 0;
	pxorc = 0;
	prshc = 0;
	pandc = 0;
	pcmpc = 0;
	pnegc = 0;
}
void set_PRNG_ON() { PRNG_ON = 1;}
void set_PRNG_OFF() { PRNG_ON = 0;}
void set_REUSE_ON(int nm)
{
	REUSE_ON = 1;
	num_masks = nm;
	if (nm> NUM_MASKS)
		printf("Insufficient mask cache size.");
	
}
void set_REUSE_OFF() { REUSE_ON = 0; L=0;}
void reset_PRNG()
{
	reset_Keccak();
	rnd_cnt=0;
	if (REUSE_ON)
	{
		L=0;
		for (int i = 0; i < num_masks; i++)
			masks[i] = rand_ring_t();
		L=1;
	}
	else
		L=0;
	
}

int get_PRNG_status() {return PRNG_ON;}
int get_REUSE_status() {return REUSE_ON;}

ring_t rand_ring_t()
{
	if (!PRNG_ON) return 1<<31;
	if (L > 0 && REUSE_ON)
	{

		return masks[L];
	}
	else
	{
		rnd_cnt++;
		ring_t t = 0;
		for(int i = 0; i < (sizeof(ring_t)/sizeof(unsigned char)); i++)
		{
			uint8_t r = RetRand();
			t |= r << (8*i);
		}

		if ((t < FP_SAFE_UB_NUM) ||
		    (t > FP_SAFE_LB_NUM))
		{
			error_cnt++;
		}

		return t;
	}
}
*/

void mask_a(fixed_point_t *a, int size, share *a_m)
{
	for (int i=0; i < size; i++)
	{
		a_m[i].s[D-1] = a[i];
		for (int j=0; j < D-1; j++)
		{
			a_m[i].s[j] = next();
			a_m[i].s[D-1] = (ring_t)(a_m[i].s[D-1] - a_m[i].s[j]);
		}
	}
}

/* Unmask an n-order encoding. */
void unmask_a(share *a_m, int size, fixed_point_t *a)
{
	for (int i=0; i < size; i++)
	{
    for (int j = 0; j < D; ++j)
    {
      a[i] += a_m[i].s[j];
    }
	}
}

void masked_mul2d(share *c, share *a, share *b)
{

	ring_t rnd, tmp_a, tmp_b, acc0, acc1;
	rnd = next();
	acc0 = rnd;
	acc1 = -rnd;
	
	tmp_a = PMUL(a[0].s[0], b[0].s[1]);
	tmp_b = PMUL(a[0].s[1], b[0].s[0]);
	acc0 = PADD(acc0, tmp_a);
	acc0 = PADD(acc0, tmp_b);
	
	tmp_a = PMUL(a[0].s[0], b[0].s[0]);
	tmp_b = PMUL(a[0].s[1], b[0].s[1]);
	acc1 = PADD(acc1, tmp_a);
	acc1 = PADD(acc1, tmp_b);

	c[0].s[0] = acc0;
	c[0].s[1] = acc1;
	L++;

}

// c=a*b
void masked_dotprod2d(share *c, share *a, share *b, int n)
{

	ring_t rnd, tmp_a, tmp_b;;

	rnd = rand_ring_t();
	c->s[0] = rnd;
	c->s[1] = -rnd;

	for (int k = 0; k < n ; k++)
	{

		tmp_a = PMUL(a[k].s[0], b[k].s[1]);
		tmp_b = PMUL(a[k].s[1], b[k].s[0]);
		c->s[0] = PADD(c->s[0], tmp_a);
		c->s[0] = PADD(c->s[0], tmp_b);
		
		tmp_a = PMUL(a[k].s[0], b[k].s[0]);
		tmp_b = PMUL(a[k].s[1], b[k].s[1]);
		c->s[1] = PADD(c->s[1], tmp_a);
		c->s[1] = PADD(c->s[1], tmp_b);
	}


}

/* Modified signature of the original `masked_dotprod2d` function */
void masked_dotprod(masked_elem_t *out, const masked_input_t *in, unsigned int n) {
#if defined(FN_CALL_MASKED_DOTPROD) && defined(BASELINE_MASKED_DOTPROD)
	ring_t tmp_a, tmp_b;

  out->s0 = in->random_word;
	out->s1 = -(in->random_word);

  const masked_elem_t *a = in->inputs;
  const masked_elem_t *b = in->weights;

	for (int k = 0; k < n ; k++)
	{
		tmp_a = PMUL(a[k].s0, b[k].s1);
		tmp_b = PMUL(a[k].s1, b[k].s0);
		out->s0 = PADD(out->s0, tmp_a);
		out->s0 = PADD(out->s0, tmp_b);
		
		tmp_a = PMUL(a[k].s0, b[k].s0);
		tmp_b = PMUL(a[k].s1, b[k].s1);
		out->s1 = PADD(out->s1, tmp_a);
		out->s1 = PADD(out->s1, tmp_b);
	}
#elif defined(FN_CALL_MASKED_DOTPROD) && defined(HARDENED_MASKED_DOTPROD_V1)
  __asm__ volatile (
    "ldr.w r8, %[rnd_word] \n\t"
    "rsb.w r9, r8, #0 \n\t"
    "add.w %[n], %[base], %[n], lsl #3\n\t"
    ".loop_check: \n\t"
    "cmp %[base], %[n]\n\t"
    "beq .exit\n\t"
    "@ Load shares with alternated pattern               \n\t"
    "ldr.w	r6, [%[base], #0] @ r6 = A[k].s0             \n\t"
    "ldr.w	r4, [%[base], %[w_s0]] @ r4 = B[k].s0        \n\t"
    "ldr.w	r5, [%[base], #4] @ r7 = A[k].s1             \n\t"
    "ldr.w	r3, [%[base], %[w_s1]] @ r3 = B[k].s1        \n\t"
    "mla r10, r5, r4, r8  @ r10 = A[k].s1 * B[k].s0 + c0 \n\t"
    "mla r8, r6, r3, r10 @ r8 = A[k].s0 * B[k].s1 + r10  \n\t"
    "mla r11, r5, r3, r9  @ r11 = A[k].s1 * B[k].s1 + c1 \n\t"
    "mla r9, r4, r6, r11  @ r9 = B[k].s0 * A[k].s0 + r11 \n\t"
    "add.w %[base], %[base], #8                          \n\t"
    "b .loop_check\n\t"
    ".exit:\n\t"
    "str.w r8, %[o_s0] @ store c0          \n\t"
    "str.w r3, %[o_s1] @ clean LSU datapath\n\t"
    "str.w r9, %[o_s1] @ store c1          \n\t"
    :    
         [base] "+r" (in)
       , [n] "+r" (n)
    :    [w_s0] "i" (DOTPROD_N * 8)
       , [w_s1] "i" (DOTPROD_N * 8 + 4)
       , [rnd_word] "m" (in->random_word)
       , [o_s0] "m" (out->s0)
       , [o_s1] "m" (out->s1)
    : "r3", "r4", "r5", "r6", "r8", "r9", "r10", "r11");
#elif defined(FN_CALL_MASKED_DOTPROD) && defined(HARDENED_MASKED_DOTPROD_V2)
	/* Hardened masked dotproduct first-order gadget */
  __asm__ volatile (
    "mov.w r12, #0 \n\t"
    "ldr.w r8, %[rnd_word] \n\t"
    "rsb.w r9, r8, #0 \n\t"
    "add.w %[n], %[base], %[n], lsl #3\n\t"
    ".loop_check: \n\t"
    "cmp %[base], %[n]\n\t"
    "beq .exit\n\t"
    "@ Load shares with alternated pattern               \n\t"
    "ldr.w	r6, [%[base], #0] @ r6 = A[k].s0             \n\t"
    "ldr.w	r4, [%[base], %[w_s0]] @ r4 = B[k].s0        \n\t"
    "ldr.w	r5, [%[base], #4] @ r7 = A[k].s1             \n\t"
    "ldr.w	r3, [%[base], %[w_s1]] @ r3 = B[k].s1        \n\t"
    "mla r10, r12, r12, r12                              \n\t"
    "mla r10, r5, r4, r8  @ r10 = A[k].s1 * B[k].s0 + c0 \n\t"
    "mla r8, r12, r12, r12                               \n\t"
    "mla r8, r6, r3, r10 @ r8 = A[k].s0 * B[k].s1 + r10  \n\t"
    "mla r11, r12, r12, r12                              \n\t"
    "mla r11, r5, r3, r9  @ r11 = A[k].s1 * B[k].s1 + c1 \n\t"
    "mla r9, r12, r12, r12                               \n\t"
    "mla r9, r4, r6, r11  @ r9 = B[k].s0 * A[k].s0 + r11 \n\t"
    "add.w %[base], %[base], #8                          \n\t"
    "b .loop_check\n\t"
    ".exit:\n\t"
    "str.w r8, %[o_s0] @ store c0          \n\t"
    "str.w r3, %[o_s1] @ clean LSU datapath\n\t"
    "str.w r9, %[o_s1] @ store c1          \n\t"
    :    
         [base] "+r" (in)
       , [n] "+r" (n)
    :    [w_s0] "i" (DOTPROD_N * 8)
       , [w_s1] "i" (DOTPROD_N * 8 + 4)
       , [rnd_word] "m" (in->random_word)
       , [o_s0] "m" (out->s0)
       , [o_s1] "m" (out->s1)
    : "r3", "r4", "r5", "r6", "r8", "r9", "r10", "r11", "r12");
#elif defined(INLINED_MASKED_DOTPROD) || !defined(MASKED_CNN)
	/* Left blank on purpose */
#else
#error "Invalid MASKED DOTPROD implementation for 'masked_dotprod' function"
#endif
}

void masked_conv(share *oc, share *ic, share *kernel, int r, int c, int s, int e, int ic_rows, int ic_cols, int k_dim)
{
	int ic_idx, kr_idx;
#if defined(INLINED_MASKED_DOTPROD) && defined(BASELINE_MASKED_DOTPROD)
	oc->s[0] = next();
	oc->s[1] = -oc->s[0];
	ring_t tmp_a, tmp_b;

	for (int k_row = s; k_row < e; k_row++)
	{
		for (int k_col = s; k_col < e; k_col++)
		{

			if ((r + k_row < 0) || (r + k_row >= ic_rows) ||
			    (c + k_col < 0) || (c + k_col >= ic_cols))
				continue;

			
			ic_idx = (r+k_row)*ic_cols + (c+k_col);
			kr_idx = (k_row+(k_dim/2))*k_dim + (k_col+(k_dim/2));

      //printf("   kernel[%d] = %x, %x", kr_idx, kernel[kr_idx].s[0], kernel[kr_idx].s[1]);
      //printf("   input[%d]  = %x, %x\n", ic_idx, ic[ic_idx].s[0], ic[ic_idx].s[1]);
			tmp_a = PMUL(ic[ic_idx].s[0], kernel[kr_idx].s[1]);
			tmp_b = PMUL(ic[ic_idx].s[1], kernel[kr_idx].s[0]);
			oc->s[0] = PADD(oc->s[0], tmp_a);
			oc->s[0] = PADD(oc->s[0], tmp_b);
			
			tmp_a = PMUL(ic[ic_idx].s[0], kernel[kr_idx].s[0]);
			tmp_b = PMUL(ic[ic_idx].s[1], kernel[kr_idx].s[1]);
			oc->s[1] = PADD(oc->s[1], tmp_a);
			oc->s[1] = PADD(oc->s[1], tmp_b);
		}
	}
  //printf("   oc.s[0] = %u, oc.s[1] = %u\n", oc->s[0], oc->s[1]);
#elif     defined(FN_CALL_MASKED_DOTPROD)   \
      && (defined(BASELINE_MASKED_DOTPROD)  \
			|| defined(HARDENED_MASKED_DOTPROD_V1)\
			|| defined(HARDENED_MASKED_DOTPROD_V2))
  masked_elem_t output = {0};
  masked_input_t input = {0};

  /* Memory buffer copy from 'ic' to 'input' for interoperability between
   * the function-based masked gadget and this library.
   */
   int i = 0;
	 for (int k_row = s; k_row < e; k_row++)
	 {
    for (int k_col = s; k_col < e; k_col++, ++i)
    {

      if ((r + k_row < 0) || (r + k_row >= ic_rows) ||
          (c + k_col < 0) || (c + k_col >= ic_cols))
          continue;

      ic_idx = (r+k_row)*ic_cols + (c+k_col);
      kr_idx = (k_row+(k_dim/2))*k_dim + (k_col+(k_dim/2));

     /* Load and store input and weight shares with an alternate pattern
      * to avoid microarchitectural leakage.
      *
      * NOTE: compiler optimisations and optimisation levels may modify the
      * specified instruction sequence.
      * In our experiments, with optimisation level -Os and
      * arm-none-eabi-gcc (15:10.3-2021.07-4) 10.3.1 20210621 (release), the
      * instruction sequence is preserved.
      */
     input.inputs[i].s0  = ic[ic_idx].s[0];
     input.weights[i].s0 = kernel[kr_idx].s[0];
     input.inputs[i].s1  = ic[ic_idx].s[1];
     input.weights[i].s1 = kernel[kr_idx].s[1];
      }
   }
  input.random_word = next();

  /* Call masked dotproduct gadget */
  masked_dotprod(&output, &input, sq(k_dim));

  /* Safely store the output shares */
  register uint32_t clean_value = 0;
  __asm__ volatile (
    "ldr.w r0, %[c0]             @ clean LSU datapath\n\t"
    "str.w r0, %[o_s0]           @ store c0          \n\t"
    "str.w %[clean_val], %[o_s1] @ clean LSU datapath\n\t"
    "ldr.w r0, %[o_s1]           @ clean LSU datapath\n\t"
    "ldr.w r0, %[c1]             @ load c1           \n\t"
    "str.w r0, %[o_s1]           @ store c1          \n\t"
    ::   [c0] "m" (output.s0)
       , [c1] "m" (output.s1)
       , [clean_val] "r" (clean_value)
       , [o_s0] "m" (oc->s[0])
       , [o_s1] "m" (oc->s[1])
    : "r0"
    );
#elif defined(INLINED_MASKED_DOTPROD) && defined(HARDENED_MASKED_DOTPROD_V2)
  register uint32_t c0 = next();
	register uint32_t c1 = -c0;
  register uint32_t clean_value = 0;

	for (int k_row = s; k_row < e; k_row++)
	{
		for (int k_col = s; k_col < e; k_col++)
		{

			if ((r + k_row < 0) || (r + k_row >= ic_rows) ||
			    (c + k_col < 0) || (c + k_col >= ic_cols))
				continue;
	
			ic_idx = (r+k_row)*ic_cols + (c+k_col);
			kr_idx = (k_row+(k_dim/2))*k_dim + (k_col+(k_dim/2));

    __asm__ volatile (
      "@ Load shares with alternated patttern                     \n\t"
      "ldr.w	r6, %[i_s0]  @ r6 = A[k].s0                         \n\t"
      "ldr.w	r4, %[w_s0]  @ r4 = B[k].s0                         \n\t"
      "ldr.w	r5, %[i_s1]  @ r7 = A[k].s1                         \n\t"
      "ldr.w	r3, %[w_s1]  @ r3 = B[k].s1                         \n\t"
      "mla r10, %[clean_val], %[clean_val], %[clean_val] \n\t"
      "mla r10, r5, r4, %[c0]  @ r10 = A[k].s1 * B[k].s0 + c0     \n\t"
      "mla %[c0], %[clean_val], %[clean_val], %[clean_val] \n\t"
      "mla	%[c0], r6, r3, r10  @ r8 = A[k].s0 * B[k].s1 + r10    \n\t"
      "mla r11, %[clean_val], %[clean_val], %[clean_val] \n\t"
      "mla r11, r5, r3, %[c1]  @ r11 = A[k].s1 * B[k].s1 + c1     \n\t"
      "mla %[c1], %[clean_val], %[clean_val], %[clean_val] \n\t"
      "mla %[c1], r4, r6, r11  @ r9 = B[k].s0 * A[k].s0 + r11     \n\t"
    :    [c0] "+r" (c0)
       , [c1] "+r" (c1)
    :    [i_s0] "m" (ic[ic_idx].s[0])
       , [i_s1] "m" (ic[ic_idx].s[1])
       , [w_s0] "m" (kernel[kr_idx].s[0])
       , [w_s1] "m" (kernel[kr_idx].s[1])
       , [clean_val] "r" (clean_value)
    : "r3", "r4", "r5", "r6", "r10", "r11");
    }
  }
  __asm__ volatile (
    "str.w %[c0], %[o_s0]             @ store c0          \n\t"
    "str.w %[clean_val], %[o_s1]      @ clean LSU datapath\n\t"
    "str.w %[c1], %[o_s1]             @ store c1          \n\t"
    ::   [c0] "r" (c0)
       , [c1] "r" (c1)
       , [clean_val] "r" (clean_value)
       , [o_s0] "m" (oc->s[0])
       , [o_s1] "m" (oc->s[1])
    :);
#elif !defined(MASKED_CNN)
#else
#error "Invalid MASKED DOTPROD implementation for 'masked_conv' function"
#endif
}

void masked_add(share *c, const share *a, const share *b)
{
	for (int i=0; i<D; i++)
	{
		c->s[i]=PADD(a->s[i], b->s[i]);
	}
}

// c = a - b
void masked_sub(share *c, share *a, share *b)
{
	for (int i=0; i<D; i++)
	{
		c->s[i]=(ring_t)PADD(a->s[i], (-b->s[i]));
	}
}

//b:=a
void masked_mov(share *b, share *a)
{
	for (int i=0; i<D; i++)
		b->s[i] = a->s[i];

}


void arithmetic_to_boolean_sni(share *a, share *b)
{
	//A:  a[1]
	//r:  a[0]
	//x': b[1]
	//r:  b[0]

	ring_t tau, gamma, omega, r;
	int8_t i;

	r = next();
	L++;
	//For 1-sni-ness
	a->s[0] = PADD(a->s[0], r);
	a->s[1] = PADD(a->s[1], -r);


	gamma = next();
	L++;
	tau = PMUL(2, gamma);
	b->s[1] = PXOR(gamma, a->s[0]);
	omega = PAND(gamma, b->s[1]);
	b->s[1] = PXOR(tau, a->s[1]);
	gamma = PXOR(gamma, b->s[1]);
	gamma = PAND(gamma, a->s[0]);
	omega = PXOR(omega, gamma);
	gamma = PAND(tau, a->s[1]);
	omega = PXOR(omega, gamma);
	for (i=1; i < RING_BITS; i++)
	{
		gamma = PAND(tau, a->s[0]);
		gamma = PXOR(gamma, omega);
		tau = PAND(tau, a->s[1]);
		gamma = PXOR(gamma, tau);
		tau = PMUL(2, gamma);
	}
	b->s[1] = PXOR(b->s[1], tau);
	b->s[0] = a->s[0];
}

void boolean_to_arithmetic_sni(share *b, share *a)
{

	//x': b[1]
	//r : b[0]
	//A : a[1]
	//r : a[0]
	ring_t tau, gamma, r;

	//For 1-sni-ness
	r = next();
	L++;
	b->s[0] = PXOR(b->s[0], r);
	b->s[1] = PXOR(b->s[1], r);

	gamma = next();
	L++;
	tau = PXOR(b->s[1], gamma);
	tau = PADD(tau, -gamma);
	tau = PXOR(tau, b->s[1]);
	gamma = PXOR(gamma, b->s[0]);
	a->s[1] = PXOR(b->s[1], gamma);
	a->s[1] = PADD(a->s[1], -gamma);
	a->s[1] = PXOR(a->s[1], tau);
	a->s[0] = b->s[0];
}

void masked_cmp(share* c, share* d, share *a, share *b)
{
	share t[1], boolean_shares[1], msb_shares[1];
	
	masked_sub(t, a, b);

	arithmetic_to_boolean_sni(t, boolean_shares);
	for (int k = 0; k < D; k++)
		msb_shares[0].s[k] = PRSHIFT(((boolean_shares[0].s[k])& 0x80000000), 31);


	// d = (a < b) 
	boolean_to_arithmetic_sni(msb_shares, d);
	L -= 2;
	
	// c = (a > b)
	msb_shares->s[D-1] = PXOR(msb_shares[0].s[D-1], 1);
	boolean_to_arithmetic_sni(msb_shares, c);

}


void masked_trunc_sni(share *a)
{
	ring_t r;
	r = next();

	a->s[0] = PRSHIFT(a->s[0], FP_FRACTIONAL_BITS);
	ring_t tmp = PRSHIFT((-(a->s[1])), FP_FRACTIONAL_BITS);
	a->s[1] = PADD(RING_MAX_NUM, - tmp);

	//For 1-sni-ness
	a->s[0] = PADD(a->s[0], r);
	a->s[1] = PADD(a->s[1], -r);
}
