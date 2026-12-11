#include "slang-cpp-prelude.h"

#ifdef SLANG_PRELUDE_NAMESPACE
using namespace SLANG_PRELUDE_NAMESPACE;
#endif

#line 1430 "out/kanren_search.slang"
struct GlobalParams_0 {
	RWStructuredBuffer<int32_t> W_0;
	RWStructuredBuffer<int32_t> H_0;
	RWStructuredBuffer<int32_t> R_0;
	RWStructuredBuffer<int32_t> S_0;
	RWStructuredBuffer<int32_t> C_0;
	RWStructuredBuffer<int32_t> EV_0;
	RWStructuredBuffer<int32_t> K_0;
	RWStructuredBuffer<int32_t> KV_0;
	RWStructuredBuffer<int32_t> MP_0;
	RWStructuredBuffer<int32_t> OC_0;
	RWStructuredBuffer<int32_t> B_0;
	RWStructuredBuffer<int32_t> RS_0;
	RWStructuredBuffer<int32_t> CP_0;
	RWStructuredBuffer<int32_t> TR_0;
};

#line 1430
struct KernelContext_0 {
	GlobalParams_0 *globalParams_0;
};

#line 30
static void die_0(int32_t code_0, KernelContext_0 *kernelContext_0) {
#line 31
	if ((*(&(kernelContext_0->globalParams_0->R_0)[int(1)])) == int(0)) {
#line 32
		*(&(kernelContext_0->globalParams_0->R_0)[int(1)]) = code_0;

#line 31
	}

	return;
}

#line 36
static int32_t alloc_0(int32_t n_0, KernelContext_0 *kernelContext_1) {
#line 37
	int32_t *_S1 = (&(kernelContext_1->globalParams_0->R_0)[int(0)]);

#line 37
	int32_t t_0 = *_S1;
	int32_t _S2 = *_S1 + n_0;

#line 38
	if (_S2 > (*(&(kernelContext_1->globalParams_0->R_0)[int(15)]))) {
#line 38
		die_0(int(1), kernelContext_1);

		return int(64);
	}
	*(&(kernelContext_1->globalParams_0->R_0)[int(0)]) = _S2;
	return t_0;
}

static int32_t mk_0(int32_t tag_0, KernelContext_0 *kernelContext_2) {
#line 46
	int32_t _S3 = alloc_0(int(4), kernelContext_2);

	*(&(kernelContext_2->globalParams_0->H_0)[_S3]) = tag_0;
	*(&(kernelContext_2->globalParams_0->H_0)[_S3 + int(1)]) = int(0);
	return _S3;
}

#line 247
static int32_t konst_new_0(int32_t i_0, KernelContext_0 *kernelContext_3) {
#line 248
	int32_t k_0 = int(5) + int(3) * *(&(kernelContext_3->globalParams_0->W_0)[int(1)]) + int(3) * i_0;
	int32_t *_S4 = (&(kernelContext_3->globalParams_0->W_0)[k_0]);

#line 249
	int32_t kind_0 = *_S4;

#line 249
	int32_t t_1;

	if ((*_S4) == int(1)) {
#line 251
		int32_t _S5 = mk_0(int(2), kernelContext_3);

		*(&(kernelContext_3->globalParams_0->H_0)[_S5 + int(2)]) = *(&(kernelContext_3->globalParams_0->W_0)[k_0 + int(1)]);
		*(&(kernelContext_3->globalParams_0->H_0)[_S5 + int(3)]) = *(&(kernelContext_3->globalParams_0->W_0)[k_0 + int(2)]);

#line 254
		t_1 = _S5;

#line 251
	} else {
		if (kind_0 == int(2)) {
#line 256
			int32_t _S6 = mk_0(int(3), kernelContext_3);

			*(&(kernelContext_3->globalParams_0->H_0)[_S6 + int(2)]) = *(&(kernelContext_3->globalParams_0->W_0)[k_0 + int(1)]);
			*(&(kernelContext_3->globalParams_0->H_0)[_S6 + int(3)]) = *(&(kernelContext_3->globalParams_0->W_0)[k_0 + int(2)]);

#line 259
			t_1 = _S6;

#line 256
		} else {
			if (kind_0 == int(3)) {
#line 261
				int32_t _S7 = mk_0(int(4), kernelContext_3);

				int32_t *_S8 = (&(kernelContext_3->globalParams_0->H_0)[_S7 + int(1)]);

#line 263
				if ((*(&(kernelContext_3->globalParams_0->W_0)[k_0 + int(1)])) != int(0)) {
#line 263
					t_1 = int(1);

#line 263
				} else {
#line 263
					t_1 = int(0);

#line 263
				}

#line 263
				*_S8 = t_1;

#line 263
				t_1 = _S7;

#line 261
			} else {
#line 261
				int32_t _S9 = mk_0(int(5), kernelContext_3);

#line 266
				*(&(kernelContext_3->globalParams_0->H_0)[_S9 + int(1)]) = *(&(kernelContext_3->globalParams_0->W_0)[k_0 + int(1)]);

#line 266
				t_1 = _S9;

#line 261
			}

#line 256
		}

#line 251
	}

#line 270
	return t_1;
}

#line 74
static void reroot_0(int32_t v0_0, KernelContext_0 *kernelContext_4) {
#line 74
	bool _S10;
	if ((*(&(kernelContext_4->globalParams_0->H_0)[v0_0])) == int(1)) {
#line 76
		return;
	}

#line 76
	int32_t x_0 = v0_0;

#line 76
	int32_t sp_0 = int(0);

	for (;;) {
#line 80
		if ((*(&(kernelContext_4->globalParams_0->H_0)[x_0])) == int(2)) {
#line 80
			_S10 = (*(&(kernelContext_4->globalParams_0->R_0)[int(1)])) == int(0);

#line 80
		} else {
#line 80
			_S10 = false;

#line 80
		}

#line 80
		if (_S10) {
		} else {
#line 80
			break;
		}

#line 81
		if (sp_0 > (*(&(kernelContext_4->globalParams_0->R_0)[int(23)]) - int(1))) {
#line 81
			die_0(int(1), kernelContext_4);

			return;
		}
		*(&(kernelContext_4->globalParams_0->RS_0)[sp_0]) = x_0;
		int32_t _S11 = sp_0 + int(1);

#line 86
		x_0 = *(&(kernelContext_4->globalParams_0->H_0)[x_0 + int(3)]);

#line 86
		sp_0 = _S11;

#line 80
	}

#line 89
	for (;;) {
#line 89
		if (sp_0 > int(0)) {
#line 89
			_S10 = (*(&(kernelContext_4->globalParams_0->R_0)[int(1)])) == int(0);

#line 89
		} else {
#line 89
			_S10 = false;

#line 89
		}

#line 89
		if (_S10) {
		} else {
#line 89
			break;
		}

#line 90
		int32_t sp_1 = sp_0 - int(1);
		int32_t *_S12 = (&(kernelContext_4->globalParams_0->RS_0)[sp_1]);

#line 91
		int32_t d_0 = *_S12;
		int32_t r_0 = *(&(kernelContext_4->globalParams_0->H_0)[*_S12 + int(3)]);
		int32_t *_S13 = (&(kernelContext_4->globalParams_0->H_0)[*_S12 + int(1)]);

#line 93
		int32_t i_1 = *_S13;
		int32_t old_0 = *(&(kernelContext_4->globalParams_0->B_0)[*_S13]);
		*(&(kernelContext_4->globalParams_0->B_0)[*_S13]) = *(&(kernelContext_4->globalParams_0->H_0)[*_S12 + int(2)]);
		*(&(kernelContext_4->globalParams_0->H_0)[r_0]) = int(2);
		*(&(kernelContext_4->globalParams_0->H_0)[r_0 + int(1)]) = i_1;
		*(&(kernelContext_4->globalParams_0->H_0)[r_0 + int(2)]) = old_0;
		*(&(kernelContext_4->globalParams_0->H_0)[r_0 + int(3)]) = d_0;
		*(&(kernelContext_4->globalParams_0->H_0)[d_0]) = int(1);

#line 100
		sp_0 = sp_1;

#line 89
	}

#line 102
	return;
}

#line 1249
static int32_t push_0(int32_t pc_0, int32_t next_0, KernelContext_0 *kernelContext_5) {
#line 1249
	int32_t _S14 = alloc_0(int(2), kernelContext_5);

	*(&(kernelContext_5->globalParams_0->H_0)[_S14]) = pc_0;
	*(&(kernelContext_5->globalParams_0->H_0)[_S14 + int(1)]) = next_0;
	return _S14;
}

#line 273
static int32_t konst_0(int32_t i_2, KernelContext_0 *kernelContext_6) {
#line 274
	return *(&(kernelContext_6->globalParams_0->H_0)[*(&(kernelContext_6->globalParams_0->R_0)[int(34)]) + i_2]);
}

static int32_t inst_0(int32_t *pc_1, int32_t frame_0, KernelContext_0 *kernelContext_7) {
	*(&(kernelContext_7->globalParams_0->S_0)[int(0)]) = int(8);

#line 279
	int32_t sp_2 = int(1);
	for (;;) {
#line 280
		bool _S15;

#line 280
		if (sp_2 > int(0)) {
#line 280
			_S15 = (*(&(kernelContext_7->globalParams_0->R_0)[int(1)])) == int(0);

#line 280
		} else {
#line 280
			_S15 = false;

#line 280
		}

#line 280
		if (_S15) {
		} else {
#line 280
			break;
		}

#line 281
		int32_t sp_3 = sp_2 - int(1);
		int32_t hole_0 = *(&(kernelContext_7->globalParams_0->S_0)[sp_3]);
		int32_t k_1 = *(&(kernelContext_7->globalParams_0->W_0)[*pc_1]);
		*pc_1 = *pc_1 + int(1);

#line 284
		int32_t t_2;

#line 284
		int32_t sp_4;

		if (k_1 == int(1)) {
#line 287
			int32_t _S16 = *(&(kernelContext_7->globalParams_0->H_0)[frame_0 + *(&(kernelContext_7->globalParams_0->W_0)[*pc_1])]);
			*pc_1 = *pc_1 + int(1);

#line 288
			t_2 = _S16;

#line 288
			sp_4 = sp_3;

#line 286
		} else {
			if (k_1 == int(2)) {
#line 290
				int32_t _S17 = konst_0(*(&(kernelContext_7->globalParams_0->W_0)[*pc_1]), kernelContext_7);

				*pc_1 = *pc_1 + int(1);

#line 292
				t_2 = _S17;

#line 292
				sp_4 = sp_3;

#line 290
			} else {
				if (k_1 == int(4)) {
#line 294
					t_2 = int(16);

#line 294
					sp_4 = sp_3;

#line 294
				} else {
					int32_t _S18 = sp_3 + int(2);

#line 297
					if (_S18 > (*(&(kernelContext_7->globalParams_0->R_0)[int(16)]))) {
#line 297
						die_0(int(1), kernelContext_7);

						return int(16);
					}

#line 299
					int32_t _S19 = mk_0(int(7), kernelContext_7);

					*(&(kernelContext_7->globalParams_0->S_0)[sp_3]) = _S19 + int(3);
					*(&(kernelContext_7->globalParams_0->S_0)[sp_3 + int(1)]) = _S19 + int(2);

#line 303
					t_2 = _S19;

#line 303
					sp_4 = _S18;

#line 294
				}

#line 290
			}

#line 286
		}

#line 308
		*(&(kernelContext_7->globalParams_0->H_0)[hole_0]) = t_2;

#line 308
		sp_2 = sp_4;

#line 280
	}

#line 310
	return *(&(kernelContext_7->globalParams_0->H_0)[int(8)]);
}

#line 104
static int32_t walk_0(int32_t t0_0, int32_t s_0, KernelContext_0 *kernelContext_8) {
#line 105
	if (s_0 != int(0)) {
#line 105
		reroot_0(s_0, kernelContext_8);

#line 105
	}

#line 105
	int32_t t_3 = t0_0;

	for (;;) {
#line 109
		bool _S20;

#line 109
		if ((*(&(kernelContext_8->globalParams_0->H_0)[t_3])) == int(1)) {
#line 109
			_S20 = (*(&(kernelContext_8->globalParams_0->R_0)[int(1)])) == int(0);

#line 109
		} else {
#line 109
			_S20 = false;

#line 109
		}

#line 109
		if (_S20) {
		} else {
#line 109
			break;
		}

#line 109
		bool _S21;
		if (s_0 == int(0)) {
#line 110
			_S21 = (*(&(kernelContext_8->globalParams_0->R_0)[int(24)])) == int(0);

#line 110
		} else {
#line 110
			_S21 = false;

#line 110
		}

#line 110
		if (_S21) {
#line 111
			return t_3;
		}
		int32_t *_S22 = (&(kernelContext_8->globalParams_0->H_0)[t_3 + int(1)]);

#line 113
		int32_t id_0 = *_S22;

#line 113
		bool _S23;
		if ((*_S22) < int(0)) {
#line 114
			_S23 = true;

#line 114
		} else {
#line 114
			_S23 = id_0 > (*(&(kernelContext_8->globalParams_0->R_0)[int(22)]) - int(1));

#line 114
		}

#line 114
		if (_S23) {
#line 115
			return t_3;
		}
		int32_t *_S24 = (&(kernelContext_8->globalParams_0->B_0)[id_0]);

#line 117
		int32_t b_0 = *_S24;
		if ((*_S24) == int(0)) {
#line 119
			return t_3;
		}

#line 119
		t_3 = b_0;

#line 109
	}

#line 123
	return t_3;
}

#line 156
static int32_t occurs_0(int32_t vid_0, int32_t t0_1, int32_t s_1, KernelContext_0 *kernelContext_9) {
	*(&(kernelContext_9->globalParams_0->OC_0)[int(0)]) = t0_1;

#line 158
	int32_t sp_5 = int(1);
	for (;;) {
#line 159
		bool _S25;

#line 159
		if (sp_5 > int(0)) {
#line 159
			_S25 = (*(&(kernelContext_9->globalParams_0->R_0)[int(1)])) == int(0);

#line 159
		} else {
#line 159
			_S25 = false;

#line 159
		}

#line 159
		if (_S25) {
		} else {
#line 159
			break;
		}

#line 160
		int32_t sp_6 = sp_5 - int(1);

#line 160
		int32_t _S26 = walk_0(*(&(kernelContext_9->globalParams_0->OC_0)[sp_6]), s_1, kernelContext_9);

		if ((*(&(kernelContext_9->globalParams_0->H_0)[_S26])) == int(1)) {
#line 163
			if ((*(&(kernelContext_9->globalParams_0->H_0)[_S26 + int(1)])) == vid_0) {
#line 164
				return int(1);
			}

#line 164
			sp_5 = sp_6;

#line 162
		} else {
#line 162
			int32_t sp_7;

#line 167
			if ((*(&(kernelContext_9->globalParams_0->H_0)[_S26])) == int(7)) {
#line 168
				int32_t _S27 = sp_6 + int(2);

#line 168
				if (_S27 > (*(&(kernelContext_9->globalParams_0->R_0)[int(21)]))) {
#line 168
					die_0(int(1), kernelContext_9);

					return int(1);
				}
				*(&(kernelContext_9->globalParams_0->OC_0)[sp_6]) = *(&(kernelContext_9->globalParams_0->H_0)[_S26 + int(3)]);
				*(&(kernelContext_9->globalParams_0->OC_0)[sp_6 + int(1)]) = *(&(kernelContext_9->globalParams_0->H_0)[_S26 + int(2)]);

#line 173
				sp_7 = _S27;

#line 167
			} else {
#line 167
				sp_7 = sp_6;

#line 167
			}

#line 167
			sp_5 = sp_7;

#line 162
		}

#line 159
	}

#line 178
	return int(0);
}

#line 126
static int32_t ext_0(int32_t s_2, int32_t x_1, int32_t t_4, KernelContext_0 *kernelContext_10) {
#line 126
	bool _S28;
	if (x_1 < int(0)) {
#line 127
		_S28 = true;

#line 127
	} else {
#line 127
		_S28 = x_1 > (*(&(kernelContext_10->globalParams_0->R_0)[int(22)]) - int(1));

#line 127
	}

#line 127
	if (_S28) {
#line 127
		die_0(int(1), kernelContext_10);

		return s_2;
	}
	if ((*(&(kernelContext_10->globalParams_0->R_0)[int(24)])) == int(1)) {
#line 132
		if ((*(&(kernelContext_10->globalParams_0->R_0)[int(29)])) > (*(&(kernelContext_10->globalParams_0->R_0)[int(33)]) - int(1))) {
#line 132
			die_0(int(1), kernelContext_10);

			return s_2;
		}
		*(&(kernelContext_10->globalParams_0->B_0)[x_1]) = t_4;
		*(&(kernelContext_10->globalParams_0->TR_0)[*(&(kernelContext_10->globalParams_0->R_0)[int(29)])]) = x_1;
		*(&(kernelContext_10->globalParams_0->R_0)[int(29)]) = *(&(kernelContext_10->globalParams_0->R_0)[int(29)]) + int(1);
		return s_2;
	}

#line 139
	reroot_0(s_2, kernelContext_10);

#line 139
	int32_t _S29 = alloc_0(int(4), kernelContext_10);

	*(&(kernelContext_10->globalParams_0->H_0)[_S29]) = int(1);
	*(&(kernelContext_10->globalParams_0->H_0)[_S29 + int(1)]) = int(0);
	*(&(kernelContext_10->globalParams_0->H_0)[_S29 + int(2)]) = int(0);
	*(&(kernelContext_10->globalParams_0->H_0)[_S29 + int(3)]) = int(0);
	int32_t old_1 = *(&(kernelContext_10->globalParams_0->B_0)[x_1]);
	*(&(kernelContext_10->globalParams_0->B_0)[x_1]) = t_4;
	*(&(kernelContext_10->globalParams_0->H_0)[s_2]) = int(2);
	*(&(kernelContext_10->globalParams_0->H_0)[s_2 + int(1)]) = x_1;
	*(&(kernelContext_10->globalParams_0->H_0)[s_2 + int(2)]) = old_1;
	*(&(kernelContext_10->globalParams_0->H_0)[s_2 + int(3)]) = _S29;
	return _S29;
}

#line 181
static int32_t unify_0(int32_t u0_0, int32_t v0_1, int32_t *s_3, KernelContext_0 *kernelContext_11) {
	*(&(kernelContext_11->globalParams_0->S_0)[int(0)]) = u0_0;
	*(&(kernelContext_11->globalParams_0->S_0)[int(1)]) = v0_1;

#line 184
	int32_t sp_8 = int(1);
	for (;;) {
#line 185
		bool _S30;

#line 185
		if (sp_8 > int(0)) {
#line 185
			_S30 = (*(&(kernelContext_11->globalParams_0->R_0)[int(1)])) == int(0);

#line 185
		} else {
#line 185
			_S30 = false;

#line 185
		}

#line 185
		if (_S30) {
		} else {
#line 185
			break;
		}

#line 186
		int32_t sp_9 = sp_8 - int(1);
		int32_t _S31 = int(2) * sp_9;

#line 187
		int32_t _S32 = walk_0(*(&(kernelContext_11->globalParams_0->S_0)[_S31]), *s_3, kernelContext_11);
		int32_t _S33 = _S31 + int(1);

#line 188
		int32_t _S34 = walk_0(*(&(kernelContext_11->globalParams_0->S_0)[_S33]), *s_3, kernelContext_11);
		int32_t *_S35 = (&(kernelContext_11->globalParams_0->H_0)[_S32]);

#line 189
		int32_t tu_0 = *_S35;
		int32_t tw_0 = *(&(kernelContext_11->globalParams_0->H_0)[_S34]);
		bool _S36 = (*_S35) == int(1);

#line 191
		bool _S37;

#line 191
		if (_S36) {
#line 191
			_S37 = tw_0 == int(1);

#line 191
		} else {
#line 191
			_S37 = false;

#line 191
		}

#line 191
		bool _S38;

#line 191
		if (_S37) {
#line 191
			_S38 = (*(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(1)])) == (*(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(1)]));

#line 191
		} else {
#line 191
			_S38 = false;

#line 191
		}

#line 191
		int32_t sp_10;

#line 191
		if (_S38) {
#line 191
			sp_10 = sp_9;

#line 191
		} else {
#line 191
			bool _S39;

			if (_S36) {
#line 195
				if (tw_0 == int(7)) {
#line 195
					int32_t _S40 = occurs_0(*(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(1)]), _S34, *s_3, kernelContext_11);

#line 195
					_S39 = _S40 == int(1);

#line 195
				} else {
#line 195
					_S39 = false;

#line 195
				}

#line 195
				if (_S39) {
#line 196
					return int(0);
				}

#line 196
				int32_t _S41 = ext_0(*s_3, *(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(1)]), _S34, kernelContext_11);

				*s_3 = _S41;

#line 198
				sp_10 = sp_9;

#line 194
			} else {
				if (tw_0 == int(1)) {
#line 201
					if (tu_0 == int(7)) {
#line 201
						int32_t _S42 = occurs_0(*(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(1)]), _S32, *s_3, kernelContext_11);

#line 201
						_S39 = _S42 == int(1);

#line 201
					} else {
#line 201
						_S39 = false;

#line 201
					}

#line 201
					if (_S39) {
#line 202
						return int(0);
					}

#line 202
					int32_t _S43 = ext_0(*s_3, *(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(1)]), _S32, kernelContext_11);

					*s_3 = _S43;

#line 204
					sp_10 = sp_9;

#line 200
				} else {
					if (tu_0 != tw_0) {
#line 207
						return int(0);
					} else {
#line 209
						if (tu_0 == int(2)) {
#line 209
							_S39 = true;

#line 209
						} else {
#line 209
							_S39 = tu_0 == int(3);

#line 209
						}

#line 209
						bool _S44;

#line 209
						if (_S39) {
#line 210
							if ((*(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(2)])) != (*(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(2)]))) {
#line 210
								_S44 = true;

#line 210
							} else {
#line 210
								_S44 = (*(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(3)])) != (*(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(3)]));

#line 210
							}

#line 210
							if (_S44) {
#line 211
								return int(0);
							}

#line 211
							sp_10 = sp_9;

#line 209
						} else {
							if (tu_0 == int(4)) {
#line 214
								_S44 = true;

#line 214
							} else {
#line 214
								_S44 = tu_0 == int(5);

#line 214
							}

#line 214
							if (_S44) {
#line 215
								if ((*(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(1)])) != (*(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(1)]))) {
#line 216
									return int(0);
								}

#line 216
								sp_10 = sp_9;

#line 214
							} else {
								if (tu_0 == int(7)) {
#line 220
									if ((_S31 + int(4)) > (*(&(kernelContext_11->globalParams_0->R_0)[int(16)]))) {
#line 220
										die_0(int(1), kernelContext_11);

										return int(0);
									}
									if (((*(&(kernelContext_11->globalParams_0->R_0)[int(14)])) & int(2)) == int(0)) {
#line 225
										*(&(kernelContext_11->globalParams_0->S_0)[_S31]) = *(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(3)]);
										*(&(kernelContext_11->globalParams_0->S_0)[_S33]) = *(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(3)]);
										*(&(kernelContext_11->globalParams_0->S_0)[_S31 + int(2)]) = *(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(2)]);
										*(&(kernelContext_11->globalParams_0->S_0)[_S31 + int(3)]) = *(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(2)]);

#line 224
									} else {
										*(&(kernelContext_11->globalParams_0->S_0)[_S31]) = *(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(2)]);
										*(&(kernelContext_11->globalParams_0->S_0)[_S33]) = *(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(2)]);
										*(&(kernelContext_11->globalParams_0->S_0)[_S31 + int(2)]) = *(&(kernelContext_11->globalParams_0->H_0)[_S32 + int(3)]);
										*(&(kernelContext_11->globalParams_0->S_0)[_S31 + int(3)]) = *(&(kernelContext_11->globalParams_0->H_0)[_S34 + int(3)]);

#line 224
									}

#line 224
									sp_10 = sp_9 + int(2);

#line 219
								} else {
#line 219
									sp_10 = sp_9;

#line 219
								}

#line 214
							}

#line 209
						}

#line 206
					}

#line 200
				}

#line 194
			}

#line 191
		}

#line 191
		sp_8 = sp_10;

#line 185
	}

#line 244
	return int(1);
}

#line 53
static int64_t ld64_0(int32_t a_0, KernelContext_0 *kernelContext_12) {
#line 54
	return int64_t(uint64_t(uint32_t(*(&(kernelContext_12->globalParams_0->H_0)[a_0]))) | (uint64_t(uint32_t(*(&(kernelContext_12->globalParams_0->H_0)[a_0 + int(1)]))) << int(32)));
}

#line 62
static double ldf_0(int32_t a_1, KernelContext_0 *kernelContext_13) {
#line 63
	return (U32_asdouble((uint32_t(*(&(kernelContext_13->globalParams_0->H_0)[a_1]))), (uint32_t(*(&(kernelContext_13->globalParams_0->H_0)[a_1 + int(1)])))));
}

static void stf_0(int32_t a_2, double x_2, KernelContext_0 *kernelContext_14) {
#line 67
	uint32_t lo_0;
	uint32_t hi_0;
	F64_asuint((x_2), (&lo_0), (&hi_0));
	*(&(kernelContext_14->globalParams_0->H_0)[a_2]) = int32_t(lo_0);
	*(&(kernelContext_14->globalParams_0->H_0)[a_2 + int(1)]) = int32_t(hi_0);
	return;
}

#line 679
static int32_t arith_0(int32_t aop_0, int32_t x_3, int32_t y_0, KernelContext_0 *kernelContext_15) {
#line 680
	int32_t *_S45 = (&(kernelContext_15->globalParams_0->H_0)[x_3]);

#line 680
	int32_t tx_0 = *_S45;
	int32_t ty_0 = *(&(kernelContext_15->globalParams_0->H_0)[y_0]);

	bool _S46 = (*_S45) == int(2);

#line 683
	bool _S47;

#line 683
	if (_S46) {
#line 683
		_S47 = true;

#line 683
	} else {
#line 683
		_S47 = tx_0 == int(3);

#line 683
	}

#line 683
	if (_S47) {
#line 683
		_S47 = tx_0 == ty_0;

#line 683
	} else {
#line 683
		_S47 = false;

#line 683
	}

#line 683
	int32_t r_1;

#line 683
	if (_S47) {
#line 684
		bool _S48 = aop_0 == int(4);

#line 684
		if (_S48) {
#line 684
			_S47 = true;

#line 684
		} else {
#line 684
			_S47 = aop_0 == int(5);

#line 684
		}

#line 684
		if (_S47) {
#line 684
			int32_t _S49 = mk_0(int(4), kernelContext_15);

			if (_S46) {
#line 686
				int64_t _S50 = ld64_0(x_3 + int(2), kernelContext_15);

#line 686
				int64_t _S51 = ld64_0(y_0 + int(2), kernelContext_15);

				int32_t *_S52 = (&(kernelContext_15->globalParams_0->H_0)[_S49 + int(1)]);

#line 689
				if (_S48) {
#line 689
					if (_S50 < _S51) {
#line 689
						r_1 = int(1);

#line 689
					} else {
#line 689
						r_1 = int(0);

#line 689
					}

#line 689
				} else {
#line 689
					if (_S50 <= _S51) {
#line 689
						r_1 = int(1);

#line 689
					} else {
#line 689
						r_1 = int(0);

#line 689
					}

#line 689
				}

#line 689
				*_S52 = r_1;

#line 686
			} else {
#line 686
				double _S53 = ldf_0(x_3 + int(2), kernelContext_15);

#line 686
				double _S54 = ldf_0(y_0 + int(2), kernelContext_15);

#line 693
				int32_t *_S55 = (&(kernelContext_15->globalParams_0->H_0)[_S49 + int(1)]);

#line 693
				if (_S48) {
#line 693
					if (_S53 < _S54) {
#line 693
						r_1 = int(1);

#line 693
					} else {
#line 693
						r_1 = int(0);

#line 693
					}

#line 693
				} else {
#line 693
					if (_S53 <= _S54) {
#line 693
						r_1 = int(1);

#line 693
					} else {
#line 693
						r_1 = int(0);

#line 693
					}

#line 693
				}

#line 693
				*_S55 = r_1;

#line 686
			}

#line 686
			r_1 = _S49;

#line 684
		} else {
#line 696
			if (_S46) {
#line 696
				int32_t _S56 = mk_0(int(2), kernelContext_15);

				int32_t a_3 = *(&(kernelContext_15->globalParams_0->H_0)[x_3 + int(2)]);
				int32_t b_1 = *(&(kernelContext_15->globalParams_0->H_0)[y_0 + int(2)]);

				if (aop_0 == int(1)) {
#line 701
					r_1 = int32_t(uint32_t(a_3) + uint32_t(b_1));

#line 701
				} else {
					if (aop_0 == int(2)) {
#line 704
						r_1 = int32_t(uint32_t(a_3) - uint32_t(b_1));

#line 704
					} else {
						if (aop_0 == int(3)) {
#line 707
							r_1 = int32_t(uint32_t(a_3) * uint32_t(b_1));

#line 707
						} else {
							if (b_1 == int(0)) {
#line 710
								r_1 = int(0);

#line 710
							} else {
								if (a_3 == int(-2147483648)) {
#line 713
									_S47 = b_1 == int(-1);

#line 713
								} else {
#line 713
									_S47 = false;

#line 713
								}

#line 713
								if (_S47) {
#line 714
									if (aop_0 == int(6)) {
#line 714
										r_1 = a_3;

#line 714
									} else {
#line 714
										r_1 = int(0);

#line 714
									}

#line 713
								} else {
									if (aop_0 == int(6)) {
#line 719
										int32_t _S57 = a_3 / b_1;

#line 719
										r_1 = _S57;

#line 718
									} else {
										int32_t _S58 = a_3 % b_1;

#line 721
										r_1 = _S58;

#line 718
									}

#line 713
								}

#line 710
							}

#line 707
						}

#line 704
					}

#line 701
				}

#line 728
				*(&(kernelContext_15->globalParams_0->H_0)[_S56 + int(2)]) = r_1;
				int32_t *_S59 = (&(kernelContext_15->globalParams_0->H_0)[_S56 + int(3)]);

#line 729
				if (r_1 < int(0)) {
#line 729
					r_1 = int(-1);

#line 729
				} else {
#line 729
					r_1 = int(0);

#line 729
				}

#line 729
				*_S59 = r_1;

#line 729
				r_1 = _S56;

#line 696
			} else {
#line 731
				if (aop_0 == int(6)) {
#line 731
					_S47 = true;

#line 731
				} else {
#line 731
					_S47 = aop_0 == int(7);

#line 731
				}

#line 731
				if (_S47) {
#line 731
					r_1 = int(0);

#line 731
				} else {
#line 731
					int32_t _S60 = mk_0(int(3), kernelContext_15);

#line 731
					double _S61 = ldf_0(x_3 + int(2), kernelContext_15);

#line 731
					double _S62 = ldf_0(y_0 + int(2), kernelContext_15);

#line 737
					double _S63 = _S61 * _S62;

#line 737
					double q_0;
					if (aop_0 == int(1)) {
#line 738
						q_0 = _S61 + _S62;

#line 738
					} else {
#line 738
						q_0 = _S63;

#line 738
					}

					if (aop_0 == int(2)) {
#line 741
						q_0 = _S61 - _S62;

#line 741
					}

#line 741
					stf_0(_S60 + int(2), q_0, kernelContext_15);

#line 741
					r_1 = _S60;

#line 731
				}

#line 696
			}

#line 684
		}

#line 683
	} else {
#line 683
		r_1 = int(0);

#line 683
	}

#line 749
	return r_1;
}

#line 1256
static int32_t dfs_0(int32_t resume_0, KernelContext_0 *kernelContext_16) {
#line 1256
	bool _S64;

#line 1256
	GlobalParams_0 *_S65;
	int32_t _S66 = *(&(kernelContext_16->globalParams_0->R_0)[int(25)]);
	int32_t _S67 = *(&(kernelContext_16->globalParams_0->R_0)[int(26)]);
	int32_t _S68 = *(&(kernelContext_16->globalParams_0->R_0)[int(27)]);
	int32_t _S69 = *(&(kernelContext_16->globalParams_0->R_0)[int(30)]);

	int32_t pc_2 = int(0);

	*(&(kernelContext_16->globalParams_0->R_0)[int(11)]) = int(0);
	int32_t s0_0 = int(0);

#line 1265
	int32_t go_0 = int(1);

#line 1265
	int32_t bt_0 = resume_0;

#line 1265
	int32_t gs_0 = _S66;

#line 1265
	int32_t vars_0 = _S68;

#line 1265
	int32_t lg_0 = _S67;
	for (;;) {
#line 1266
		bool _S70;

#line 1266
		if (go_0 == int(1)) {
#line 1266
			_S70 = (*(&(kernelContext_16->globalParams_0->R_0)[int(1)])) == int(0);

#line 1266
		} else {
#line 1266
			_S70 = false;

#line 1266
		}

#line 1266
		if (_S70) {
		} else {
#line 1266
			break;
		}

#line 1266
		int32_t go_1;

#line 1266
		int32_t gs_1;

#line 1266
		int32_t bt_1;

#line 1266
		int32_t vars_1;

#line 1266
		int32_t lg_1;
		if (bt_0 == int(1)) {
			if ((*(&(kernelContext_16->globalParams_0->R_0)[int(28)])) == int(0)) {
#line 1269
				go_1 = int(0);

#line 1269
				gs_1 = gs_0;

#line 1269
				vars_1 = vars_0;

#line 1269
				lg_1 = lg_0;

#line 1269
			} else {
				*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) = *(&(kernelContext_16->globalParams_0->R_0)[int(28)]) - int(6);
				int32_t k_2 = *(&(kernelContext_16->globalParams_0->R_0)[int(28)]);
				for (;;) {
#line 1274
					int32_t *_S71 = (&(kernelContext_16->globalParams_0->R_0)[int(29)]);

#line 1274
					int32_t _S72 = k_2 + int(2);

#line 1274
					_S65 = kernelContext_16->globalParams_0;

#line 1274
					if ((*_S71) > (*(&(kernelContext_16->globalParams_0->CP_0)[_S72]))) {
					} else {
#line 1274
						break;
					}

#line 1275
					*(&(kernelContext_16->globalParams_0->R_0)[int(29)]) = *(&(kernelContext_16->globalParams_0->R_0)[int(29)]) - int(1);
					*(&(kernelContext_16->globalParams_0->B_0)[*(&(kernelContext_16->globalParams_0->TR_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(29)])])]) = int(0);

#line 1274
				}

				*(&(kernelContext_16->globalParams_0->R_0)[int(0)]) = *(&(_S65->CP_0)[k_2 + int(3)]);
				int32_t _S73 = *(&(_S65->CP_0)[k_2 + int(4)]);
				int32_t _S74 = *(&(_S65->CP_0)[k_2 + int(5)]);

#line 1280
				int32_t _S75 = push_0(*(&(_S65->CP_0)[k_2]), *(&(_S65->CP_0)[k_2 + int(1)]), kernelContext_16);

#line 1280
				go_1 = go_0;

#line 1280
				gs_1 = _S75;

#line 1280
				vars_1 = _S74;

#line 1280
				lg_1 = _S73;

#line 1269
			}

#line 1269
			bt_1 = int(0);

#line 1267
		} else {
#line 1284
			if (gs_0 == int(0)) {
#line 1284
				int32_t _S76 = alloc_0(int(4), kernelContext_16);

				*(&(kernelContext_16->globalParams_0->H_0)[_S76]) = int(0);
				*(&(kernelContext_16->globalParams_0->H_0)[_S76 + int(1)]) = int(0);
				*(&(kernelContext_16->globalParams_0->H_0)[_S76 + int(2)]) = vars_0;
				*(&(kernelContext_16->globalParams_0->H_0)[_S76 + int(3)]) = lg_0;
				*(&(kernelContext_16->globalParams_0->R_0)[int(12)]) = _S76;
				*(&(kernelContext_16->globalParams_0->R_0)[int(11)]) = int(1);

#line 1291
				go_1 = int(0);

#line 1291
				bt_1 = bt_0;

#line 1291
				gs_1 = gs_0;

#line 1291
				vars_1 = vars_0;

#line 1291
				lg_1 = lg_0;

#line 1284
			} else {
#line 1294
				if ((*(&(kernelContext_16->globalParams_0->R_0)[int(2)])) == int(0)) {
#line 1294
					die_0(int(2), kernelContext_16);

					return int(0);
				}
				*(&(kernelContext_16->globalParams_0->R_0)[int(2)]) = *(&(kernelContext_16->globalParams_0->R_0)[int(2)]) - int(1);
				int32_t *_S77 = (&(kernelContext_16->globalParams_0->H_0)[gs_0]);

#line 1299
				pc_2 = *_S77;
				int32_t gs_2 = *(&(kernelContext_16->globalParams_0->H_0)[gs_0 + int(1)]);
				int32_t *_S78 = (&(kernelContext_16->globalParams_0->W_0)[*_S77]);

#line 1301
				int32_t op_0 = *_S78;
				pc_2 = *_S77 + int(1);
				if ((*_S78) == int(1)) {
#line 1303
					bt_1 = bt_0;

#line 1303
					go_1 = gs_2;

#line 1303
					gs_1 = vars_0;

#line 1303
					vars_1 = lg_0;

#line 1303
				} else {
					if (op_0 == int(2)) {
#line 1306
						bt_1 = int(1);

#line 1306
						go_1 = gs_2;

#line 1306
						gs_1 = vars_0;

#line 1306
						vars_1 = lg_0;

#line 1306
					} else {
#line 1306
						bool _S79;

						if (op_0 == int(3)) {
#line 1309
							_S79 = true;

#line 1309
						} else {
#line 1309
							_S79 = op_0 == int(4);

#line 1309
						}

#line 1309
						if (_S79) {
#line 1309
							int32_t _S80 = inst_0(&pc_2, _S69, kernelContext_16);

#line 1309
							int32_t _S81 = inst_0(&pc_2, _S69, kernelContext_16);

							int32_t _S82 = *(&(kernelContext_16->globalParams_0->R_0)[int(29)]);

#line 1312
							int32_t _S83 = unify_0(_S80, _S81, &s0_0, kernelContext_16);

							if (op_0 == int(4)) {
#line 1315
								for (;;) {
#line 1315
									if ((*(&(kernelContext_16->globalParams_0->R_0)[int(29)])) > _S82) {
									} else {
#line 1315
										break;
									}

#line 1316
									*(&(kernelContext_16->globalParams_0->R_0)[int(29)]) = *(&(kernelContext_16->globalParams_0->R_0)[int(29)]) - int(1);
									*(&(kernelContext_16->globalParams_0->B_0)[*(&(kernelContext_16->globalParams_0->TR_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(29)])])]) = int(0);

#line 1315
								}

								if (_S83 == int(1)) {
#line 1319
									bt_1 = int(1);

#line 1319
								} else {
#line 1319
									bt_1 = bt_0;

#line 1319
								}

#line 1314
							} else {
#line 1323
								if (_S83 == int(0)) {
#line 1323
									bt_1 = int(1);

#line 1323
								} else {
#line 1323
									bt_1 = bt_0;

#line 1323
								}

#line 1314
							}

#line 1314
							go_1 = gs_2;

#line 1314
							gs_1 = vars_0;

#line 1314
							vars_1 = lg_0;

#line 1309
						} else {
#line 1328
							if (op_0 == int(5)) {
#line 1329
								int32_t g2_0 = pc_2 + int(1) + *(&(kernelContext_16->globalParams_0->W_0)[pc_2]);
								int32_t _S84 = pc_2 + int(1);

#line 1330
								pc_2 = _S84;

#line 1330
								int32_t _S85 = push_0(g2_0, gs_2, kernelContext_16);

#line 1330
								int32_t _S86 = push_0(_S84, _S85, kernelContext_16);

#line 1330
								bt_1 = bt_0;

#line 1330
								go_1 = _S86;

#line 1330
								gs_1 = vars_0;

#line 1330
								vars_1 = lg_0;

#line 1328
							} else {
								if (op_0 == int(6)) {
#line 1334
									int32_t g2_1 = pc_2 + int(1) + *(&(kernelContext_16->globalParams_0->W_0)[pc_2]);
									pc_2 = pc_2 + int(1);
									if ((*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) + int(6)) > (*(&(kernelContext_16->globalParams_0->R_0)[int(32)]))) {
#line 1336
										die_0(int(1), kernelContext_16);

										return int(0);
									}
									*(&(kernelContext_16->globalParams_0->CP_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(28)])]) = g2_1;
									*(&(kernelContext_16->globalParams_0->CP_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) + int(1)]) = gs_2;
									*(&(kernelContext_16->globalParams_0->CP_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) + int(2)]) = *(&(kernelContext_16->globalParams_0->R_0)[int(29)]);
									*(&(kernelContext_16->globalParams_0->CP_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) + int(3)]) = *(&(kernelContext_16->globalParams_0->R_0)[int(0)]);
									*(&(kernelContext_16->globalParams_0->CP_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) + int(4)]) = lg_0;
									*(&(kernelContext_16->globalParams_0->CP_0)[*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) + int(5)]) = vars_0;
									*(&(kernelContext_16->globalParams_0->R_0)[int(28)]) = *(&(kernelContext_16->globalParams_0->R_0)[int(28)]) + int(6);

#line 1346
									int32_t _S87 = push_0(pc_2, gs_2, kernelContext_16);

#line 1346
									bt_1 = bt_0;

#line 1346
									go_1 = _S87;

#line 1346
									gs_1 = vars_0;

#line 1346
									vars_1 = lg_0;

#line 1333
								} else {
#line 1349
									if (op_0 == int(8)) {
#line 1350
										int32_t aop_1 = *(&(kernelContext_16->globalParams_0->W_0)[pc_2]);
										pc_2 = pc_2 + int(1);

#line 1351
										int32_t _S88 = inst_0(&pc_2, _S69, kernelContext_16);

#line 1351
										int32_t _S89 = walk_0(_S88, int(0), kernelContext_16);

#line 1351
										int32_t _S90 = inst_0(&pc_2, _S69, kernelContext_16);

#line 1351
										int32_t _S91 = walk_0(_S90, int(0), kernelContext_16);

#line 1351
										int32_t _S92 = inst_0(&pc_2, _S69, kernelContext_16);

#line 1351
										int32_t _S93 = arith_0(aop_1, _S89, _S91, kernelContext_16);

#line 1356
										if (_S93 == int(0)) {
#line 1356
											bt_1 = int(1);

#line 1356
										} else {
#line 1356
											int32_t _S94 = unify_0(_S92, _S93, &s0_0, kernelContext_16);

											if (_S94 == int(0)) {
#line 1360
												bt_1 = int(1);

#line 1360
											} else {
#line 1360
												bt_1 = bt_0;

#line 1360
											}

#line 1356
										}

#line 1356
										go_1 = vars_0;

#line 1356
										gs_1 = lg_0;

#line 1349
									} else {
#line 1349
										bool _S95;

#line 1365
										if (op_0 == int(9)) {
#line 1365
											int32_t _S96 = alloc_0(int(4), kernelContext_16);

											*(&(kernelContext_16->globalParams_0->H_0)[_S96]) = *(&(kernelContext_16->globalParams_0->W_0)[pc_2]);
											int32_t _S97 = _S96 + int(1);

#line 1368
											*(&(kernelContext_16->globalParams_0->H_0)[_S97]) = *(&(kernelContext_16->globalParams_0->W_0)[pc_2 + int(1)]);
											pc_2 = pc_2 + int(2);
											int32_t *_S98 = (&(kernelContext_16->globalParams_0->H_0)[_S97]);

#line 1370
											int32_t n_1 = *_S98;

#line 1370
											int32_t _S99 = alloc_0(*_S98 + int(1), kernelContext_16);

											*(&(kernelContext_16->globalParams_0->H_0)[_S96 + int(2)]) = _S99;

#line 1372
											go_1 = int(0);

											for (;;) {
#line 1374
												if (go_1 < n_1) {
#line 1374
													_S95 = (*(&(kernelContext_16->globalParams_0->R_0)[int(1)])) == int(0);

#line 1374
												} else {
#line 1374
													_S95 = false;

#line 1374
												}

#line 1374
												if (_S95) {
												} else {
#line 1374
													break;
												}

#line 1374
												int32_t _S100 = inst_0(&pc_2, _S69, kernelContext_16);

												*(&(kernelContext_16->globalParams_0->H_0)[_S99 + go_1]) = _S100;

#line 1376
												go_1 = go_1 + int(1);

#line 1374
											}

#line 1379
											*(&(kernelContext_16->globalParams_0->H_0)[_S96 + int(3)]) = lg_0;

#line 1379
											bt_1 = bt_0;

#line 1379
											go_1 = vars_0;

#line 1379
											gs_1 = _S96;

#line 1365
										} else {
#line 1382
											if (op_0 == int(10)) {
#line 1382
												int32_t _S101 = alloc_0(int(3), kernelContext_16);

												*(&(kernelContext_16->globalParams_0->H_0)[_S101]) = *(&(kernelContext_16->globalParams_0->W_0)[pc_2]);
												pc_2 = pc_2 + int(1);

#line 1385
												int32_t _S102 = inst_0(&pc_2, _S69, kernelContext_16);

												int32_t *_S103 = (&(kernelContext_16->globalParams_0->H_0)[_S101 + int(1)]);

#line 1387
												int32_t _S104 = walk_0(_S102, int(0), kernelContext_16);

#line 1387
												*_S103 = _S104;
												*(&(kernelContext_16->globalParams_0->H_0)[_S101 + int(2)]) = vars_0;

#line 1388
												bt_1 = bt_0;

#line 1388
												go_1 = _S101;

#line 1382
											} else {
#line 1391
												if (op_0 == int(11)) {
#line 1392
													int32_t _S105 = *(&(kernelContext_16->globalParams_0->W_0)[pc_2]);
													pc_2 = pc_2 + int(1);

#line 1393
													int32_t _S106 = inst_0(&pc_2, _S69, kernelContext_16);

#line 1393
													go_1 = vars_0;

													for (;;) {
#line 1396
														bool _S107 = go_1 != int(0);

#line 1396
														_S64 = _S107;

#line 1396
														if (_S107) {
#line 1396
															_S95 = (*(&(kernelContext_16->globalParams_0->H_0)[go_1])) != _S105;

#line 1396
														} else {
#line 1396
															_S95 = false;

#line 1396
														}

#line 1396
														if (_S95) {
														} else {
#line 1396
															break;
														}

#line 1396
														go_1 = *(&(kernelContext_16->globalParams_0->H_0)[go_1 + int(2)]);

#line 1396
													}

													if (_S64) {
#line 1400
														gs_1 = *(&(kernelContext_16->globalParams_0->H_0)[go_1 + int(1)]);

#line 1400
													} else {
#line 1400
														gs_1 = int(16);

#line 1400
													}

#line 1400
													int32_t _S108 = unify_0(_S106, gs_1, &s0_0, kernelContext_16);

													if (_S108 == int(0)) {
#line 1404
														bt_1 = int(1);

#line 1404
													} else {
#line 1404
														bt_1 = bt_0;

#line 1404
													}

#line 1391
												} else {
#line 1391
													die_0(int(3), kernelContext_16);

#line 1409
													return int(0);
												}

#line 1409
												go_1 = vars_0;

#line 1382
											}

#line 1382
											gs_1 = lg_0;

#line 1365
										}

#line 1349
									}

#line 1259
									int32_t _S109 = go_1;

#line 1258
									int32_t _S110 = gs_1;

#line 1258
									go_1 = gs_2;

#line 1258
									gs_1 = _S109;

#line 1258
									vars_1 = _S110;

#line 1333
								}

#line 1328
							}

#line 1309
						}

#line 1306
					}

#line 1303
				}

#line 1257
				int32_t _S111 = go_1;

				int32_t _S112 = gs_1;

#line 1258
				int32_t _S113 = vars_1;

#line 1258
				go_1 = go_0;

#line 1258
				gs_1 = _S111;

#line 1258
				vars_1 = _S112;

#line 1258
				lg_1 = _S113;

#line 1284
			}

#line 1267
		}

#line 1267
		go_0 = go_1;

#line 1267
		bt_0 = bt_1;

#line 1267
		gs_0 = gs_1;

#line 1267
		vars_0 = vars_1;

#line 1267
		lg_0 = lg_1;

#line 1266
	}

#line 1422
	*(&(kernelContext_16->globalParams_0->R_0)[int(25)]) = gs_0;
	*(&(kernelContext_16->globalParams_0->R_0)[int(26)]) = lg_0;
	*(&(kernelContext_16->globalParams_0->R_0)[int(27)]) = vars_0;
	return int(0);
}

#line 378
static int32_t sn_0(int32_t kind_1, KernelContext_0 *kernelContext_17) {
#line 378
	int32_t _S114 = alloc_0(int(10), kernelContext_17);

#line 378
	int32_t i_3 = int(0);

	for (;;) {
#line 381
		if (i_3 < int(10)) {
		} else {
#line 381
			break;
		}

#line 382
		*(&(kernelContext_17->globalParams_0->H_0)[_S114 + i_3]) = int(0);

#line 382
		i_3 = i_3 + int(1);

#line 381
	}

	*(&(kernelContext_17->globalParams_0->H_0)[_S114]) = kind_1;
	return _S114;
}

#line 419
static int32_t imm_0(int32_t a_4, KernelContext_0 *kernelContext_18) {
#line 419
	int32_t _S115 = sn_0(int(3), kernelContext_18);

	*(&(kernelContext_18->globalParams_0->H_0)[_S115 + int(2)]) = a_4;
	return _S115;
}

#line 389
static void cp_0(int32_t d_1, int32_t src_0, int32_t n_2, KernelContext_0 *kernelContext_19) {
#line 389
	int32_t i_4 = int(0);

	for (;;) {
#line 391
		if (i_4 < n_2) {
		} else {
#line 391
			break;
		}

#line 392
		*(&(kernelContext_19->globalParams_0->H_0)[d_1 + i_4]) = *(&(kernelContext_19->globalParams_0->H_0)[src_0 + i_4]);

#line 392
		i_4 = i_4 + int(1);

#line 391
	}

	return;
}

#line 425
static int32_t dup_state_0(int32_t st_0, KernelContext_0 *kernelContext_20) {
#line 425
	int32_t _S116 = alloc_0(int(4), kernelContext_20);

#line 425
	cp_0(_S116, st_0, int(4), kernelContext_20);

	return _S116;
}

#line 526
static int32_t copy_term_0(int32_t t0_2, int32_t s_4, int32_t st_1, int32_t store_0, KernelContext_0 *kernelContext_21) {
#line 526
	GlobalParams_0 *_S117;

	*(&(kernelContext_21->globalParams_0->S_0)[int(0)]) = int(8);
	*(&(kernelContext_21->globalParams_0->S_0)[int(1)]) = t0_2;

#line 529
	int32_t sp_11 = int(1);
	for (;;) {
#line 530
		bool _S118;

#line 530
		if (sp_11 > int(0)) {
#line 530
			_S118 = (*(&(kernelContext_21->globalParams_0->R_0)[int(1)])) == int(0);

#line 530
		} else {
#line 530
			_S118 = false;

#line 530
		}

#line 530
		if (_S118) {
		} else {
#line 530
			break;
		}

#line 531
		int32_t sp_12 = sp_11 - int(1);
		int32_t _S119 = int(2) * sp_12;

#line 532
		int32_t hole_1 = *(&(kernelContext_21->globalParams_0->S_0)[_S119]);
		int32_t _S120 = _S119 + int(1);

#line 533
		int32_t _S121 = walk_0(*(&(kernelContext_21->globalParams_0->S_0)[_S120]), s_4, kernelContext_21);

#line 533
		int32_t i_5;

#line 533
		int32_t found_0;

#line 533
		int32_t r_2;

		if ((*(&(kernelContext_21->globalParams_0->H_0)[_S121])) == int(1)) {
#line 535
			i_5 = int(0);

#line 535
			found_0 = int(0);

#line 535
			r_2 = _S121;

			for (;;) {
#line 538
				_S117 = kernelContext_21->globalParams_0;

#line 538
				bool _S122;

#line 538
				if (i_5 < (*(&(kernelContext_21->globalParams_0->R_0)[int(6)]))) {
#line 538
					_S122 = found_0 == int(0);

#line 538
				} else {
#line 538
					_S122 = false;

#line 538
				}

#line 538
				if (_S122) {
				} else {
#line 538
					break;
				}

#line 539
				int32_t _S123 = int(2) * i_5;

#line 539
				if ((*(&(kernelContext_21->globalParams_0->MP_0)[_S123])) == _S121) {
#line 540
					int32_t *_S124 = (&(kernelContext_21->globalParams_0->MP_0)[_S123 + int(1)]);

#line 540
					found_0 = int(1);

#line 540
					r_2 = *_S124;

#line 539
				}

#line 539
				i_5 = i_5 + int(1);

#line 538
			}

#line 538
			int32_t r_3;

#line 545
			if (found_0 == int(0)) {
#line 546
				if ((int(2) * *(&(_S117->R_0)[int(6)]) + int(2)) > (*(&(_S117->R_0)[int(20)]))) {
#line 546
					die_0(int(1), kernelContext_21);

					return int(16);
				}

#line 548
				int32_t _S125 = mk_0(int(1), kernelContext_21);

				if (store_0 != int(0)) {
#line 552
					*(&(kernelContext_21->globalParams_0->H_0)[_S125 + int(1)]) = int32_t(uint32_t(*(&(_S117->R_0)[int(6)])) | 2147483648U);

#line 551
				} else {
					int32_t _S126 = st_1 + int(1);

#line 554
					*(&(kernelContext_21->globalParams_0->H_0)[_S125 + int(1)]) = *(&(kernelContext_21->globalParams_0->H_0)[_S126]);
					*(&(kernelContext_21->globalParams_0->H_0)[_S126]) = *(&(kernelContext_21->globalParams_0->H_0)[_S126]) + int(1);

#line 551
				}

#line 557
				*(&(kernelContext_21->globalParams_0->MP_0)[int(2) * *(&(_S117->R_0)[int(6)])]) = _S121;
				*(&(kernelContext_21->globalParams_0->MP_0)[int(2) * *(&(_S117->R_0)[int(6)]) + int(1)]) = _S125;
				*(&(_S117->R_0)[int(6)]) = *(&(_S117->R_0)[int(6)]) + int(1);

#line 559
				r_3 = _S125;

#line 545
			} else {
#line 545
				r_3 = r_2;

#line 545
			}

#line 545
			r_2 = r_3;

#line 545
			sp_11 = sp_12;

#line 535
		} else {
#line 563
			if ((*(&(kernelContext_21->globalParams_0->H_0)[_S121])) == int(7)) {
#line 564
				if ((_S119 + int(4)) > (*(&(kernelContext_21->globalParams_0->R_0)[int(16)]))) {
#line 564
					die_0(int(1), kernelContext_21);

					return int(16);
				}

#line 566
				int32_t _S127 = mk_0(int(7), kernelContext_21);

				*(&(kernelContext_21->globalParams_0->S_0)[_S119]) = _S127 + int(3);
				*(&(kernelContext_21->globalParams_0->S_0)[_S120]) = *(&(kernelContext_21->globalParams_0->H_0)[_S121 + int(3)]);
				*(&(kernelContext_21->globalParams_0->S_0)[_S119 + int(2)]) = _S127 + int(2);
				*(&(kernelContext_21->globalParams_0->S_0)[_S119 + int(3)]) = *(&(kernelContext_21->globalParams_0->H_0)[_S121 + int(2)]);
				int32_t _S128 = sp_12 + int(2);

#line 574
				i_5 = _S127;

#line 574
				found_0 = _S128;

#line 563
			} else {
#line 563
				i_5 = _S121;

#line 563
				found_0 = sp_12;

#line 563
			}

#line 563
			r_2 = i_5;

#line 563
			sp_11 = found_0;

#line 535
		}

#line 577
		*(&(kernelContext_21->globalParams_0->H_0)[hole_1]) = r_2;

#line 530
	}

#line 579
	return *(&(kernelContext_21->globalParams_0->H_0)[int(8)]);
}

#line 594
static int32_t wait1_0(int32_t e_0, int32_t seen_0, int32_t f_0, KernelContext_0 *kernelContext_22) {
#line 594
	int32_t _S129 = sn_0(int(7), kernelContext_22);

#line 594
	int32_t _S130 = alloc_0(int(1), kernelContext_22);

	*(&(kernelContext_22->globalParams_0->H_0)[_S129 + int(8)]) = _S130;
	*(&(kernelContext_22->globalParams_0->H_0)[_S129 + int(9)]) = int(1);

#line 598
	int32_t _S131 = alloc_0(int(3), kernelContext_22);

	*(&(kernelContext_22->globalParams_0->H_0)[_S131]) = e_0;
	*(&(kernelContext_22->globalParams_0->H_0)[_S131 + int(1)]) = seen_0;
	*(&(kernelContext_22->globalParams_0->H_0)[_S131 + int(2)]) = f_0;
	*(&(kernelContext_22->globalParams_0->H_0)[_S130]) = _S131;
	return _S129;
}

#line 437
static void kput_0(int32_t x_4, KernelContext_0 *kernelContext_23) {
#line 438
	if ((*(&(kernelContext_23->globalParams_0->R_0)[int(4)])) > (*(&(kernelContext_23->globalParams_0->R_0)[int(19)]) - int(1))) {
#line 438
		die_0(int(1), kernelContext_23);

		return;
	}
	*(&(kernelContext_23->globalParams_0->K_0)[*(&(kernelContext_23->globalParams_0->R_0)[int(4)])]) = x_4;
	*(&(kernelContext_23->globalParams_0->R_0)[int(4)]) = *(&(kernelContext_23->globalParams_0->R_0)[int(4)]) + int(1);
	return;
}

#line 446
static void key_term_0(int32_t t0_3, int32_t s_5, KernelContext_0 *kernelContext_24) {
#line 446
	GlobalParams_0 *_S132;

	*(&(kernelContext_24->globalParams_0->S_0)[int(0)]) = t0_3;

#line 448
	int32_t sp_13 = int(1);
	for (;;) {
#line 449
		bool _S133;

#line 449
		if (sp_13 > int(0)) {
#line 449
			_S133 = (*(&(kernelContext_24->globalParams_0->R_0)[int(1)])) == int(0);

#line 449
		} else {
#line 449
			_S133 = false;

#line 449
		}

#line 449
		if (_S133) {
		} else {
#line 449
			break;
		}

#line 450
		int32_t sp_14 = sp_13 - int(1);

#line 450
		int32_t _S134 = walk_0(*(&(kernelContext_24->globalParams_0->S_0)[sp_14]), s_5, kernelContext_24);

		int32_t *_S135 = (&(kernelContext_24->globalParams_0->H_0)[_S134]);

#line 452
		int32_t tag_1 = *_S135;

#line 452
		kput_0(*_S135, kernelContext_24);

#line 452
		int32_t sp_15;

#line 452
		bool _S136;

#line 452
		bool _S137;

		if (tag_1 == int(1)) {
#line 454
			sp_15 = int(0);

			for (;;) {
#line 456
				_S132 = kernelContext_24->globalParams_0;

#line 456
				if (sp_15 < (*(&(kernelContext_24->globalParams_0->R_0)[int(5)]))) {
#line 456
					_S136 = sp_15 < int(1024);

#line 456
				} else {
#line 456
					_S136 = false;

#line 456
				}

#line 456
				if (_S136) {
#line 456
					_S137 = (*(&(kernelContext_24->globalParams_0->KV_0)[sp_15])) != _S134;

#line 456
				} else {
#line 456
					_S137 = false;

#line 456
				}

#line 456
				if (_S137) {
				} else {
#line 456
					break;
				}

#line 456
				sp_15 = sp_15 + int(1);

#line 456
			}

			if (sp_15 == (*(&(_S132->R_0)[int(5)]))) {
#line 460
				if (sp_15 < int(1024)) {
#line 461
					*(&(kernelContext_24->globalParams_0->KV_0)[sp_15]) = _S134;

#line 460
				}

				*(&(_S132->R_0)[int(5)]) = *(&(_S132->R_0)[int(5)]) + int(1);

#line 459
			}

#line 459
			kput_0(sp_15, kernelContext_24);

#line 459
			sp_15 = sp_14;

#line 454
		} else {
#line 467
			if (tag_1 == int(2)) {
#line 467
				_S136 = true;

#line 467
			} else {
#line 467
				_S136 = tag_1 == int(3);

#line 467
			}

#line 467
			if (_S136) {
#line 467
				kput_0(*(&(kernelContext_24->globalParams_0->H_0)[_S134 + int(2)]), kernelContext_24);

#line 467
				kput_0(*(&(kernelContext_24->globalParams_0->H_0)[_S134 + int(3)]), kernelContext_24);

#line 467
				sp_15 = sp_14;

#line 467
			} else {
				if (tag_1 == int(4)) {
#line 471
					_S137 = true;

#line 471
				} else {
#line 471
					_S137 = tag_1 == int(5);

#line 471
				}

#line 471
				if (_S137) {
#line 471
					kput_0(*(&(kernelContext_24->globalParams_0->H_0)[_S134 + int(1)]), kernelContext_24);

#line 471
					sp_15 = sp_14;

#line 471
				} else {
					if (tag_1 == int(7)) {
#line 475
						int32_t _S138 = sp_14 + int(2);

#line 475
						if (_S138 > (*(&(kernelContext_24->globalParams_0->R_0)[int(16)]))) {
#line 475
							die_0(int(1), kernelContext_24);

							return;
						}
						*(&(kernelContext_24->globalParams_0->S_0)[sp_14]) = *(&(kernelContext_24->globalParams_0->H_0)[_S134 + int(3)]);
						*(&(kernelContext_24->globalParams_0->S_0)[sp_14 + int(1)]) = *(&(kernelContext_24->globalParams_0->H_0)[_S134 + int(2)]);

#line 480
						sp_15 = _S138;

#line 474
					} else {
#line 474
						sp_15 = sp_14;

#line 474
					}

#line 471
				}

#line 467
			}

#line 454
		}

#line 454
		sp_13 = sp_15;

#line 449
	}

#line 487
	return;
}

#line 489
static void key_args_0(int32_t args_0, int32_t n_3, int32_t s_6, KernelContext_0 *kernelContext_25) {
#line 490
	*(&(kernelContext_25->globalParams_0->R_0)[int(4)]) = int(0);
	*(&(kernelContext_25->globalParams_0->R_0)[int(5)]) = int(0);

#line 491
	int32_t i_6 = int(0);

	for (;;) {
#line 493
		if (i_6 < n_3) {
		} else {
#line 493
			break;
		}

#line 493
		key_term_0(*(&(kernelContext_25->globalParams_0->H_0)[args_0 + i_6]), s_6, kernelContext_25);

#line 493
		i_6 = i_6 + int(1);

#line 493
	}

	if ((*(&(kernelContext_25->globalParams_0->R_0)[int(5)])) > int(1024)) {
#line 497
		die_0(int(5), kernelContext_25);

#line 497
	}

	return;
}

#line 502
static int32_t key_eq_0(int32_t k_3, int32_t len_0, KernelContext_0 *kernelContext_26) {
#line 503
	if (len_0 != (*(&(kernelContext_26->globalParams_0->R_0)[int(4)]))) {
#line 504
		return int(0);
	}

#line 504
	int32_t i_7 = int(0);

	for (;;) {
#line 507
		if (i_7 < len_0) {
		} else {
#line 507
			break;
		}

#line 508
		if ((*(&(kernelContext_26->globalParams_0->H_0)[k_3 + i_7])) != (*(&(kernelContext_26->globalParams_0->K_0)[i_7]))) {
#line 509
			return int(0);
		}

#line 509
		i_7 = i_7 + int(1);

#line 507
	}

#line 513
	return int(1);
}

#line 582
static int32_t table_find_0(int32_t rel_0, int32_t args_1, int32_t n_4, int32_t s_7, KernelContext_0 *kernelContext_27) {
#line 582
	key_args_0(args_1, n_4, s_7, kernelContext_27);

#line 582
	int32_t e_1 = *(&(kernelContext_27->globalParams_0->R_0)[int(3)]);

	for (;;) {
#line 585
		if (e_1 != int(0)) {
		} else {
#line 585
			break;
		}

#line 585
		bool _S139;
		if ((*(&(kernelContext_27->globalParams_0->H_0)[e_1])) == rel_0) {
#line 586
			int32_t _S140 = key_eq_0(*(&(kernelContext_27->globalParams_0->H_0)[e_1 + int(2)]), *(&(kernelContext_27->globalParams_0->H_0)[e_1 + int(3)]), kernelContext_27);

#line 586
			_S139 = _S140 == int(1);

#line 586
		} else {
#line 586
			_S139 = false;

#line 586
		}

#line 586
		if (_S139) {
#line 587
			return e_1;
		}

#line 587
		e_1 = *(&(kernelContext_27->globalParams_0->H_0)[e_1 + int(9)]);

#line 585
	}

#line 591
	return int(0);
}

#line 516
static int32_t key_copy_0(KernelContext_0 *kernelContext_28) {
#line 516
	int32_t _S141 = alloc_0(*(&(kernelContext_28->globalParams_0->R_0)[int(4)]) + int(1), kernelContext_28);

#line 516
	int32_t i_8 = int(0);

	for (;;) {
#line 519
		bool _S142;

#line 519
		if (i_8 < (*(&(kernelContext_28->globalParams_0->R_0)[int(4)]))) {
#line 519
			_S142 = (*(&(kernelContext_28->globalParams_0->R_0)[int(1)])) == int(0);

#line 519
		} else {
#line 519
			_S142 = false;

#line 519
		}

#line 519
		if (_S142) {
		} else {
#line 519
			break;
		}

#line 520
		*(&(kernelContext_28->globalParams_0->H_0)[_S141 + i_8]) = *(&(kernelContext_28->globalParams_0->K_0)[i_8]);

#line 520
		i_8 = i_8 + int(1);

#line 519
	}

	return _S141;
}

#line 397
static int32_t unit_0(int32_t st_2, KernelContext_0 *kernelContext_29) {
#line 397
	int32_t _S143 = sn_0(int(2), kernelContext_29);

	*(&(kernelContext_29->globalParams_0->H_0)[_S143 + int(1)]) = st_2;
	*(&(kernelContext_29->globalParams_0->H_0)[_S143 + int(2)]) = int(24);
	return _S143;
}

#line 431
static int32_t with_sub_0(int32_t st_3, int32_t sub_0, KernelContext_0 *kernelContext_30) {
#line 431
	int32_t _S144 = dup_state_0(st_3, kernelContext_30);

	*(&(kernelContext_30->globalParams_0->H_0)[_S144]) = sub_0;
	return _S144;
}

#line 411
static int32_t bind_0(int32_t a_5, int32_t g_0, int32_t f_1, KernelContext_0 *kernelContext_31) {
#line 411
	int32_t _S145 = sn_0(int(5), kernelContext_31);

	*(&(kernelContext_31->globalParams_0->H_0)[_S145 + int(2)]) = a_5;
	*(&(kernelContext_31->globalParams_0->H_0)[_S145 + int(4)]) = g_0;
	*(&(kernelContext_31->globalParams_0->H_0)[_S145 + int(5)]) = f_1;
	return _S145;
}

#line 404
static int32_t mplus_0(int32_t a_6, int32_t b_2, KernelContext_0 *kernelContext_32) {
#line 404
	int32_t _S146 = sn_0(int(4), kernelContext_32);

	*(&(kernelContext_32->globalParams_0->H_0)[_S146 + int(2)]) = a_6;
	*(&(kernelContext_32->globalParams_0->H_0)[_S146 + int(3)]) = b_2;
	return _S146;
}

#line 752
static int32_t eval_0(int32_t pc0_0, int32_t frame_1, int32_t st_4, KernelContext_0 *kernelContext_33) {
#line 752
	bool _S147;

	int32_t pc_3 = pc0_0;

#line 754
	int32_t mode_0 = int(0);

#line 754
	int32_t sp_16 = int(0);

#line 754
	int32_t res_0 = int(24);

	for (;;) {
#line 757
		if ((*(&(kernelContext_33->globalParams_0->R_0)[int(1)])) == int(0)) {
		} else {
#line 757
			break;
		}

#line 757
		int32_t mode_1;

#line 757
		int32_t sp_17;

#line 757
		int32_t res_1;
		if (mode_0 == int(0)) {
#line 759
			if ((*(&(kernelContext_33->globalParams_0->R_0)[int(2)])) == int(0)) {
#line 759
				die_0(int(2), kernelContext_33);

				return int(24);
			}
			*(&(kernelContext_33->globalParams_0->R_0)[int(2)]) = *(&(kernelContext_33->globalParams_0->R_0)[int(2)]) - int(1);
			int32_t *_S148 = (&(kernelContext_33->globalParams_0->W_0)[pc_3]);

#line 764
			int32_t op_1 = *_S148;
			pc_3 = pc_3 + int(1);

			if ((*_S148) == int(1)) {
#line 768
				int32_t _S149 = unit_0(st_4, kernelContext_33);

#line 768
				mode_1 = int(1);

#line 768
				sp_17 = sp_16;

#line 768
				res_1 = _S149;

#line 768
			} else {
				if (op_1 == int(2)) {
#line 771
					mode_1 = int(1);

#line 771
					sp_17 = sp_16;

#line 771
					res_1 = int(24);

#line 771
				} else {
					bool _S150 = op_1 == int(3);

#line 774
					bool _S151;

#line 774
					if (_S150) {
#line 774
						_S151 = true;

#line 774
					} else {
#line 774
						_S151 = op_1 == int(4);

#line 774
					}

#line 774
					if (_S151) {
#line 774
						int32_t _S152 = inst_0(&pc_3, frame_1, kernelContext_33);

#line 774
						int32_t _S153 = inst_0(&pc_3, frame_1, kernelContext_33);

						int32_t sub_1 = *(&(kernelContext_33->globalParams_0->H_0)[st_4]);

#line 777
						int32_t _S154 = unify_0(_S152, _S153, &sub_1, kernelContext_33);

						if (_S150) {
#line 780
							if (_S154 == int(1)) {
#line 780
								int32_t _S155 = with_sub_0(st_4, sub_1, kernelContext_33);

#line 780
								int32_t _S156 = unit_0(_S155, kernelContext_33);

#line 780
								res_1 = _S156;

#line 780
							} else {
#line 780
								res_1 = int(24);

#line 780
							}

#line 779
						} else {
#line 786
							if (_S154 == int(1)) {
#line 786
								res_1 = int(24);

#line 786
							} else {
#line 786
								int32_t _S157 = unit_0(st_4, kernelContext_33);

#line 786
								res_1 = _S157;

#line 786
							}

#line 779
						}

#line 779
						mode_1 = int(1);

#line 779
						sp_17 = sp_16;

#line 774
					} else {
#line 774
						bool _S158;

#line 793
						if (op_1 == int(5)) {
#line 793
							_S158 = true;

#line 793
						} else {
#line 793
							_S158 = op_1 == int(6);

#line 793
						}

#line 793
						if (_S158) {
#line 794
							int32_t _S159 = sp_16 + int(2);

#line 794
							if (_S159 > (*(&(kernelContext_33->globalParams_0->R_0)[int(18)]))) {
#line 794
								die_0(int(1), kernelContext_33);

								return int(24);
							}
							*(&(kernelContext_33->globalParams_0->EV_0)[sp_16]) = op_1;
							*(&(kernelContext_33->globalParams_0->EV_0)[sp_16 + int(1)]) = pc_3 + int(1) + *(&(kernelContext_33->globalParams_0->W_0)[pc_3]);

							pc_3 = pc_3 + int(1);

#line 801
							mode_1 = int(0);

#line 801
							sp_17 = _S159;

#line 801
							res_1 = int(24);

#line 793
						} else {
#line 793
							bool _S160;

#line 804
							if (op_1 == int(7)) {
#line 805
								int32_t r_4 = *(&(kernelContext_33->globalParams_0->W_0)[pc_3]);
								int32_t *_S161 = (&(kernelContext_33->globalParams_0->W_0)[pc_3 + int(1)]);

#line 806
								int32_t n_5 = *_S161;
								pc_3 = pc_3 + int(2);

#line 807
								int32_t _S162 = alloc_0(*_S161 + int(1), kernelContext_33);

#line 807
								mode_1 = int(0);

								for (;;) {
#line 810
									if (mode_1 < n_5) {
#line 810
										_S160 = (*(&(kernelContext_33->globalParams_0->R_0)[int(1)])) == int(0);

#line 810
									} else {
#line 810
										_S160 = false;

#line 810
									}

#line 810
									if (_S160) {
									} else {
#line 810
										break;
									}

#line 810
									int32_t _S163 = inst_0(&pc_3, frame_1, kernelContext_33);

									*(&(kernelContext_33->globalParams_0->H_0)[_S162 + mode_1]) = _S163;

#line 812
									mode_1 = mode_1 + int(1);

#line 810
								}

#line 810
								int32_t _S164 = sn_0(int(6), kernelContext_33);

#line 816
								*(&(kernelContext_33->globalParams_0->H_0)[_S164 + int(4)]) = r_4;
								*(&(kernelContext_33->globalParams_0->H_0)[_S164 + int(5)]) = _S162;
								*(&(kernelContext_33->globalParams_0->H_0)[_S164 + int(1)]) = st_4;

#line 818
								int32_t _S165 = imm_0(_S164, kernelContext_33);

#line 818
								res_1 = _S165;

#line 804
							} else {
#line 821
								if (op_1 == int(8)) {
#line 822
									int32_t aop_2 = *(&(kernelContext_33->globalParams_0->W_0)[pc_3]);
									pc_3 = pc_3 + int(1);

#line 823
									int32_t _S166 = inst_0(&pc_3, frame_1, kernelContext_33);

#line 823
									int32_t _S167 = walk_0(_S166, *(&(kernelContext_33->globalParams_0->H_0)[st_4]), kernelContext_33);

#line 823
									int32_t _S168 = inst_0(&pc_3, frame_1, kernelContext_33);

#line 823
									int32_t _S169 = walk_0(_S168, *(&(kernelContext_33->globalParams_0->H_0)[st_4]), kernelContext_33);

#line 823
									int32_t _S170 = inst_0(&pc_3, frame_1, kernelContext_33);

#line 823
									int32_t _S171 = arith_0(aop_2, _S167, _S169, kernelContext_33);

#line 828
									if (_S171 != int(0)) {
#line 829
										int32_t sub_2 = *(&(kernelContext_33->globalParams_0->H_0)[st_4]);

#line 829
										int32_t _S172 = unify_0(_S170, _S171, &sub_2, kernelContext_33);

										if (_S172 == int(1)) {
#line 831
											int32_t _S173 = with_sub_0(st_4, sub_2, kernelContext_33);

#line 831
											int32_t _S174 = unit_0(_S173, kernelContext_33);

#line 831
											res_1 = _S174;

#line 831
										} else {
#line 831
											res_1 = int(24);

#line 831
										}

#line 828
									} else {
#line 828
										res_1 = int(24);

#line 828
									}

#line 821
								} else {
#line 838
									if (op_1 == int(9)) {
#line 838
										int32_t _S175 = alloc_0(int(4), kernelContext_33);

										*(&(kernelContext_33->globalParams_0->H_0)[_S175]) = *(&(kernelContext_33->globalParams_0->W_0)[pc_3]);
										int32_t _S176 = _S175 + int(1);

#line 841
										*(&(kernelContext_33->globalParams_0->H_0)[_S176]) = *(&(kernelContext_33->globalParams_0->W_0)[pc_3 + int(1)]);
										pc_3 = pc_3 + int(2);
										int32_t *_S177 = (&(kernelContext_33->globalParams_0->H_0)[_S176]);

#line 843
										int32_t n_6 = *_S177;

#line 843
										int32_t _S178 = alloc_0(*_S177 + int(1), kernelContext_33);

										*(&(kernelContext_33->globalParams_0->H_0)[_S175 + int(2)]) = _S178;

#line 845
										mode_1 = int(0);

										for (;;) {
#line 847
											if (mode_1 < n_6) {
#line 847
												_S160 = (*(&(kernelContext_33->globalParams_0->R_0)[int(1)])) == int(0);

#line 847
											} else {
#line 847
												_S160 = false;

#line 847
											}

#line 847
											if (_S160) {
											} else {
#line 847
												break;
											}

#line 847
											int32_t _S179 = inst_0(&pc_3, frame_1, kernelContext_33);

											*(&(kernelContext_33->globalParams_0->H_0)[_S178 + mode_1]) = _S179;

#line 849
											mode_1 = mode_1 + int(1);

#line 847
										}

#line 852
										*(&(kernelContext_33->globalParams_0->H_0)[_S175 + int(3)]) = *(&(kernelContext_33->globalParams_0->H_0)[st_4 + int(3)]);

#line 852
										int32_t _S180 = dup_state_0(st_4, kernelContext_33);

										*(&(kernelContext_33->globalParams_0->H_0)[_S180 + int(3)]) = _S175;

#line 854
										int32_t _S181 = unit_0(_S180, kernelContext_33);

#line 854
										res_1 = _S181;

#line 838
									} else {
#line 857
										if (op_1 == int(10)) {
#line 857
											int32_t _S182 = alloc_0(int(3), kernelContext_33);

											*(&(kernelContext_33->globalParams_0->H_0)[_S182]) = *(&(kernelContext_33->globalParams_0->W_0)[pc_3]);
											pc_3 = pc_3 + int(1);

#line 860
											int32_t _S183 = inst_0(&pc_3, frame_1, kernelContext_33);

											int32_t *_S184 = (&(kernelContext_33->globalParams_0->H_0)[_S182 + int(1)]);

#line 862
											int32_t _S185 = walk_0(_S183, *(&(kernelContext_33->globalParams_0->H_0)[st_4]), kernelContext_33);

#line 862
											*_S184 = _S185;
											*(&(kernelContext_33->globalParams_0->H_0)[_S182 + int(2)]) = *(&(kernelContext_33->globalParams_0->H_0)[st_4 + int(2)]);

#line 863
											int32_t _S186 = dup_state_0(st_4, kernelContext_33);

											*(&(kernelContext_33->globalParams_0->H_0)[_S186 + int(2)]) = _S182;

#line 865
											int32_t _S187 = unit_0(_S186, kernelContext_33);

#line 865
											res_1 = _S187;

#line 857
										} else {
#line 868
											if (op_1 == int(11)) {
#line 869
												int32_t _S188 = *(&(kernelContext_33->globalParams_0->W_0)[pc_3]);
												pc_3 = pc_3 + int(1);

#line 870
												int32_t _S189 = inst_0(&pc_3, frame_1, kernelContext_33);

#line 870
												mode_1 = *(&(kernelContext_33->globalParams_0->H_0)[st_4 + int(2)]);

												for (;;) {
#line 873
													bool _S190 = mode_1 != int(0);

#line 873
													_S147 = _S190;

#line 873
													if (_S190) {
#line 873
														_S160 = (*(&(kernelContext_33->globalParams_0->H_0)[mode_1])) != _S188;

#line 873
													} else {
#line 873
														_S160 = false;

#line 873
													}

#line 873
													if (_S160) {
													} else {
#line 873
														break;
													}

#line 873
													mode_1 = *(&(kernelContext_33->globalParams_0->H_0)[mode_1 + int(2)]);

#line 873
												}

												if (_S147) {
#line 877
													sp_17 = *(&(kernelContext_33->globalParams_0->H_0)[mode_1 + int(1)]);

#line 877
												} else {
#line 877
													sp_17 = int(16);

#line 877
												}

												int32_t sub_3 = *(&(kernelContext_33->globalParams_0->H_0)[st_4]);

#line 880
												int32_t _S191 = unify_0(_S189, sp_17, &sub_3, kernelContext_33);

												if (_S191 == int(1)) {
#line 882
													int32_t _S192 = with_sub_0(st_4, sub_3, kernelContext_33);

#line 882
													int32_t _S193 = unit_0(_S192, kernelContext_33);

#line 882
													res_1 = _S193;

#line 882
												} else {
#line 882
													res_1 = int(24);

#line 882
												}

#line 868
											} else {
#line 868
												die_0(int(3), kernelContext_33);

#line 889
												return int(24);
											}

#line 857
										}

#line 838
									}

#line 821
								}

#line 804
							}

#line 804
							mode_1 = int(1);

#line 804
							sp_17 = sp_16;

#line 793
						}

#line 774
					}

#line 771
				}

#line 768
			}

#line 758
		} else {
#line 900
			if (sp_16 == int(0)) {
#line 901
				return res_0;
			}
			int32_t sp_18 = sp_16 - int(2);
			int32_t *_S194 = (&(kernelContext_33->globalParams_0->EV_0)[sp_18]);

#line 904
			int32_t fk_0 = *_S194;
			int32_t _S195 = sp_18 + int(1);

#line 905
			int32_t fv_0 = *(&(kernelContext_33->globalParams_0->EV_0)[_S195]);
			if ((*_S194) == int(5)) {
#line 906
				int32_t _S196 = bind_0(res_0, fv_0, frame_1, kernelContext_33);

#line 906
				mode_1 = mode_0;

#line 906
				sp_17 = sp_18;

#line 906
				res_1 = _S196;

#line 906
			} else {
				if (fk_0 == int(6)) {
#line 910
					*(&(kernelContext_33->globalParams_0->EV_0)[sp_18]) = int(7);
					*(&(kernelContext_33->globalParams_0->EV_0)[_S195]) = res_0;
					int32_t _S197 = sp_18 + int(2);
					pc_3 = fv_0;

#line 913
					mode_1 = int(0);

#line 913
					sp_17 = _S197;

#line 913
					res_1 = res_0;

#line 909
				} else {
#line 909
					int32_t _S198 = mplus_0(fv_0, res_0, kernelContext_33);

#line 909
					mode_1 = mode_0;

#line 909
					sp_17 = sp_18;

#line 909
					res_1 = _S198;

#line 909
				}

#line 906
			}

#line 758
		}

#line 758
		mode_0 = mode_1;

#line 758
		sp_16 = sp_17;

#line 758
		res_0 = res_1;

#line 757
	}

#line 921
	return int(24);
}

#line 607
static int32_t wait_resume_0(int32_t w_0, KernelContext_0 *kernelContext_34) {
#line 608
	int32_t _S199 = *(&(kernelContext_34->globalParams_0->H_0)[w_0 + int(9)]);
	int32_t _S200 = *(&(kernelContext_34->globalParams_0->H_0)[w_0 + int(8)]);

#line 609
	int32_t i_9 = int(0);

	for (;;) {
#line 611
		if (i_9 < _S199) {
		} else {
#line 611
			break;
		}

#line 612
		int32_t *_S201 = (&(kernelContext_34->globalParams_0->H_0)[_S200 + i_9]);

#line 612
		int32_t x_5 = *_S201;
		if ((*(&(kernelContext_34->globalParams_0->H_0)[*(&(kernelContext_34->globalParams_0->H_0)[*_S201]) + int(7)])) != (*(&(kernelContext_34->globalParams_0->H_0)[*_S201 + int(1)]))) {
#line 614
			if (_S199 == int(1)) {
#line 615
				return *(&(kernelContext_34->globalParams_0->H_0)[x_5 + int(2)]);
			}

#line 615
			int32_t _S202 = sn_0(int(7), kernelContext_34);

#line 615
			int32_t _S203 = alloc_0(_S199, kernelContext_34);

			*(&(kernelContext_34->globalParams_0->H_0)[_S202 + int(8)]) = _S203;

#line 619
			int32_t j_0 = int(0);

#line 619
			int32_t cnt_0 = int(0);

			for (;;) {
#line 622
				bool _S204;

#line 622
				if (j_0 < _S199) {
#line 622
					_S204 = (*(&(kernelContext_34->globalParams_0->R_0)[int(1)])) == int(0);

#line 622
				} else {
#line 622
					_S204 = false;

#line 622
				}

#line 622
				if (_S204) {
				} else {
#line 622
					break;
				}

#line 623
				if (j_0 != i_9) {
#line 624
					*(&(kernelContext_34->globalParams_0->H_0)[_S203 + cnt_0]) = *(&(kernelContext_34->globalParams_0->H_0)[_S200 + j_0]);

#line 624
					cnt_0 = cnt_0 + int(1);

#line 623
				}

#line 623
				j_0 = j_0 + int(1);

#line 622
			}

#line 629
			*(&(kernelContext_34->globalParams_0->H_0)[_S202 + int(9)]) = cnt_0;

#line 629
			int32_t _S205 = mplus_0(*(&(kernelContext_34->globalParams_0->H_0)[x_5 + int(2)]), _S202, kernelContext_34);
			return _S205;
		}

#line 630
		i_9 = i_9 + int(1);

#line 611
	}

#line 634
	return int(0);
}

static int32_t wait_merge_0(int32_t a_7, int32_t b_3, KernelContext_0 *kernelContext_35) {
#line 637
	bool _S206;

#line 637
	int32_t _S207 = sn_0(int(7), kernelContext_35);

	int32_t *_S208 = (&(kernelContext_35->globalParams_0->H_0)[a_7 + int(9)]);

#line 639
	int32_t na_0 = *_S208;
	int32_t *_S209 = (&(kernelContext_35->globalParams_0->H_0)[b_3 + int(9)]);

#line 640
	int32_t nb_0 = *_S209;
	int32_t _S210 = *_S208 + *_S209;

#line 641
	int32_t _S211 = alloc_0(_S210, kernelContext_35);
	*(&(kernelContext_35->globalParams_0->H_0)[_S207 + int(8)]) = _S211;
	*(&(kernelContext_35->globalParams_0->H_0)[_S207 + int(9)]) = _S210;

#line 643
	int32_t i_10 = int(0);

	for (;;) {
#line 645
		if (i_10 < na_0) {
#line 645
			_S206 = (*(&(kernelContext_35->globalParams_0->R_0)[int(1)])) == int(0);

#line 645
		} else {
#line 645
			_S206 = false;

#line 645
		}

#line 645
		if (_S206) {
		} else {
#line 645
			break;
		}

#line 646
		*(&(kernelContext_35->globalParams_0->H_0)[_S211 + i_10]) = *(&(kernelContext_35->globalParams_0->H_0)[*(&(kernelContext_35->globalParams_0->H_0)[a_7 + int(8)]) + i_10]);

#line 646
		i_10 = i_10 + int(1);

#line 645
	}

#line 645
	i_10 = int(0);

#line 650
	for (;;) {
#line 650
		if (i_10 < nb_0) {
#line 650
			_S206 = (*(&(kernelContext_35->globalParams_0->R_0)[int(1)])) == int(0);

#line 650
		} else {
#line 650
			_S206 = false;

#line 650
		}

#line 650
		if (_S206) {
		} else {
#line 650
			break;
		}

#line 651
		*(&(kernelContext_35->globalParams_0->H_0)[_S211 + na_0 + i_10]) = *(&(kernelContext_35->globalParams_0->H_0)[*(&(kernelContext_35->globalParams_0->H_0)[b_3 + int(8)]) + i_10]);

#line 651
		i_10 = i_10 + int(1);

#line 650
	}

	return _S207;
}

static int32_t wait_map_0(int32_t w_1, int32_t kind_2, int32_t goal_0, int32_t frame_2, int32_t entry_0, KernelContext_0 *kernelContext_36) {
#line 657
	int32_t _S212 = sn_0(int(7), kernelContext_36);

	int32_t *_S213 = (&(kernelContext_36->globalParams_0->H_0)[w_1 + int(9)]);

#line 659
	int32_t nw_0 = *_S213;

#line 659
	int32_t _S214 = alloc_0(*_S213, kernelContext_36);

	*(&(kernelContext_36->globalParams_0->H_0)[_S212 + int(8)]) = _S214;
	*(&(kernelContext_36->globalParams_0->H_0)[_S212 + int(9)]) = nw_0;

#line 662
	int32_t i_11 = int(0);

	for (;;) {
#line 664
		bool _S215;

#line 664
		if (i_11 < nw_0) {
#line 664
			_S215 = (*(&(kernelContext_36->globalParams_0->R_0)[int(1)])) == int(0);

#line 664
		} else {
#line 664
			_S215 = false;

#line 664
		}

#line 664
		if (_S215) {
		} else {
#line 664
			break;
		}

#line 664
		int32_t _S216 = alloc_0(int(3), kernelContext_36);

#line 664
		cp_0(_S216, *(&(kernelContext_36->globalParams_0->H_0)[*(&(kernelContext_36->globalParams_0->H_0)[w_1 + int(8)]) + i_11]), int(3), kernelContext_36);

#line 664
		int32_t _S217 = sn_0(kind_2, kernelContext_36);

		int32_t _S218 = _S216 + int(2);

#line 668
		*(&(kernelContext_36->globalParams_0->H_0)[_S217 + int(2)]) = *(&(kernelContext_36->globalParams_0->H_0)[_S218]);
		*(&(kernelContext_36->globalParams_0->H_0)[_S217 + int(4)]) = goal_0;
		*(&(kernelContext_36->globalParams_0->H_0)[_S217 + int(5)]) = frame_2;
		*(&(kernelContext_36->globalParams_0->H_0)[_S217 + int(6)]) = entry_0;
		*(&(kernelContext_36->globalParams_0->H_0)[_S218]) = _S217;
		*(&(kernelContext_36->globalParams_0->H_0)[_S214 + i_11]) = _S216;

#line 673
		i_11 = i_11 + int(1);

#line 664
	}

#line 676
	return _S212;
}

#line 924
static int32_t whnf_0(int32_t s0_1, KernelContext_0 *kernelContext_37) {
#line 924
	bool _S219;

#line 924
	int32_t _S220;

#line 924
	int32_t mode_2 = int(0);

#line 924
	int32_t cur_0 = s0_1;

#line 924
	int32_t sp_19 = int(0);

#line 924
	int32_t res_2 = int(24);

#line 929
	for (;;) {
#line 929
		if ((*(&(kernelContext_37->globalParams_0->R_0)[int(1)])) == int(0)) {
		} else {
#line 929
			break;
		}

#line 929
		int32_t sp_20;

#line 929
		int32_t kk_0;

#line 929
		int32_t mode_3;

#line 929
		int32_t cur_1;

#line 929
		int32_t res_3;

#line 929
		bool _S221;

#line 929
		bool _S222;

#line 929
		bool _S223;
		if (mode_2 == int(0)) {
#line 931
			if ((*(&(kernelContext_37->globalParams_0->R_0)[int(2)])) == int(0)) {
#line 931
				die_0(int(2), kernelContext_37);

				return int(24);
			}
			*(&(kernelContext_37->globalParams_0->R_0)[int(2)]) = *(&(kernelContext_37->globalParams_0->R_0)[int(2)]) - int(1);
			int32_t *_S224 = (&(kernelContext_37->globalParams_0->H_0)[cur_0]);

#line 936
			int32_t k_4 = *_S224;
			if ((*_S224) == int(1)) {
#line 937
				_S221 = true;

#line 937
			} else {
#line 937
				_S221 = k_4 == int(2);

#line 937
			}

#line 937
			if (_S221) {
#line 937
				_S222 = true;

#line 937
			} else {
#line 937
				if (k_4 == int(3)) {
#line 937
					_S222 = true;

#line 937
				} else {
#line 937
					_S222 = k_4 == int(7);

#line 937
				}

#line 937
			}

#line 937
			if (_S222) {
#line 937
				mode_3 = int(1);

#line 937
				cur_1 = cur_0;

#line 937
				sp_20 = sp_19;

#line 937
				res_3 = cur_0;

#line 937
			} else {
				if (k_4 == int(4)) {
#line 941
					_S223 = true;

#line 941
				} else {
#line 941
					_S223 = k_4 == int(5);

#line 941
				}

#line 941
				bool _S225;

#line 941
				if (_S223) {
#line 941
					_S225 = true;

#line 941
				} else {
#line 941
					_S225 = k_4 == int(9);

#line 941
				}

#line 941
				if (_S225) {
#line 942
					int32_t _S226 = sp_19 + int(3);

#line 942
					if (_S226 > (*(&(kernelContext_37->globalParams_0->R_0)[int(17)]))) {
#line 942
						die_0(int(1), kernelContext_37);

						return int(24);
					}
					*(&(kernelContext_37->globalParams_0->C_0)[sp_19]) = k_4;
					*(&(kernelContext_37->globalParams_0->C_0)[sp_19 + int(1)]) = cur_0;
					*(&(kernelContext_37->globalParams_0->C_0)[sp_19 + int(2)]) = int(0);

					int32_t *_S227 = (&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(2)]);

#line 950
					mode_3 = mode_2;

#line 950
					cur_1 = *_S227;

#line 950
					sp_20 = _S226;

#line 950
					res_3 = res_2;

#line 941
				} else {
#line 941
					bool _S228;

#line 952
					if (k_4 == int(8)) {
#line 953
						int32_t *_S229 = (&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(6)]);

#line 953
						int32_t e_2 = *_S229;
						int32_t _S230 = *(&(kernelContext_37->globalParams_0->H_0)[*_S229 + int(1)]);

						int32_t _S231 = cur_0 + int(3);

#line 956
						if ((*(&(kernelContext_37->globalParams_0->H_0)[_S231])) < int(0)) {
#line 957
							*(&(kernelContext_37->globalParams_0->H_0)[_S231]) = *(&(kernelContext_37->globalParams_0->H_0)[e_2 + int(7)]);

#line 956
						}

#line 956
						sp_20 = int(0);

#line 956
						mode_3 = mode_2;

#line 956
						res_3 = res_2;

						for (;;) {
#line 959
							bool _S232 = sp_20 == int(0);

#line 959
							_S219 = _S232;

#line 959
							if (_S232) {
#line 959
								_S228 = (*(&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(7)])) < (*(&(kernelContext_37->globalParams_0->H_0)[_S231]));

#line 959
							} else {
#line 959
								_S228 = false;

#line 959
							}

#line 959
							bool _S233;

#line 959
							if (_S228) {
#line 959
								_S233 = (*(&(kernelContext_37->globalParams_0->R_0)[int(1)])) == int(0);

#line 959
							} else {
#line 959
								_S233 = false;

#line 959
							}

#line 959
							if (_S233) {
							} else {
#line 959
								break;
							}

#line 960
							int32_t _S234 = cur_0 + int(7);

#line 960
							int32_t *_S235 = (&(kernelContext_37->globalParams_0->H_0)[_S234]);

#line 960
							int32_t i_12 = *_S235;
							*(&(kernelContext_37->globalParams_0->H_0)[_S234]) = *_S235 + int(1);

#line 961
							int32_t _S236 = dup_state_0(*(&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(1)]), kernelContext_37);

							*(&(kernelContext_37->globalParams_0->R_0)[int(6)]) = int(0);
							int32_t sub_4 = *(&(kernelContext_37->globalParams_0->H_0)[_S236]);

#line 964
							kk_0 = int(0);

#line 964
							cur_1 = int(1);

							for (;;) {
#line 967
								bool _S237;

#line 967
								if (kk_0 < _S230) {
#line 967
									_S237 = cur_1 == int(1);

#line 967
								} else {
#line 967
									_S237 = false;

#line 967
								}

#line 967
								if (_S237) {
								} else {
#line 967
									break;
								}

#line 967
								int32_t _S238 = copy_term_0(*(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_2 + int(4)]) + i_12 * _S230 + kk_0]), int(0), _S236, int(0), kernelContext_37);

#line 967
								int32_t _S239 = unify_0(*(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(5)]) + kk_0]), _S238, &sub_4, kernelContext_37);

#line 967
								kk_0 = kk_0 + int(1);

#line 967
								cur_1 = _S239;

#line 967
							}

#line 972
							if (cur_1 == int(1)) {
#line 973
								*(&(kernelContext_37->globalParams_0->H_0)[_S236]) = sub_4;

#line 973
								int32_t _S240 = sn_0(int(8), kernelContext_37);

#line 973
								cp_0(_S240, cur_0, int(10), kernelContext_37);

#line 973
								int32_t _S241 = sn_0(int(2), kernelContext_37);

								*(&(kernelContext_37->globalParams_0->H_0)[_S241 + int(1)]) = _S236;
								*(&(kernelContext_37->globalParams_0->H_0)[_S241 + int(2)]) = _S240;

#line 978
								sp_20 = int(1);

#line 978
								mode_3 = int(1);

#line 978
								res_3 = _S241;

#line 972
							}

#line 959
						}

#line 984
						if (_S219) {
#line 984
							int32_t _S242 = sn_0(int(8), kernelContext_37);

#line 984
							cp_0(_S242, cur_0, int(10), kernelContext_37);

							*(&(kernelContext_37->globalParams_0->H_0)[_S242 + int(3)]) = int(-1);

#line 987
							int32_t _S243 = wait1_0(e_2, *(&(kernelContext_37->globalParams_0->H_0)[_S231]), _S242, kernelContext_37);

#line 987
							kk_0 = int(1);

#line 987
							cur_1 = _S243;

#line 984
						} else {
#line 984
							kk_0 = mode_3;

#line 984
							cur_1 = res_3;

#line 984
						}

#line 928
						int32_t _S244 = cur_1;

#line 928
						mode_3 = kk_0;

#line 928
						cur_1 = cur_0;

#line 928
						res_3 = _S244;

#line 952
					} else {
#line 992
						if (k_4 == int(6)) {
#line 993
							int32_t *_S245 = (&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(4)]);

#line 993
							int32_t rel_1 = *_S245;
							int32_t base_0 = int(5) + int(3) * *_S245;
							int32_t *_S246 = (&(kernelContext_37->globalParams_0->W_0)[base_0]);
							int32_t np_0 = (*_S246) & int(2147483647);
							int32_t ns_0 = *(&(kernelContext_37->globalParams_0->W_0)[base_0 + int(1)]);
							int32_t body_0 = *(&(kernelContext_37->globalParams_0->W_0)[base_0 + int(2)]);
							int32_t args_2 = *(&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(5)]);
							int32_t cst_0 = *(&(kernelContext_37->globalParams_0->H_0)[cur_0 + int(1)]);
							if ((*_S246) < int(0)) {
#line 1001
								int32_t _S247 = table_find_0(rel_1, args_2, np_0, *(&(kernelContext_37->globalParams_0->H_0)[cst_0]), kernelContext_37);

								if (_S247 != int(0)) {
#line 1003
									int32_t _S248 = sn_0(int(8), kernelContext_37);

									*(&(kernelContext_37->globalParams_0->H_0)[_S248 + int(6)]) = _S247;
									*(&(kernelContext_37->globalParams_0->H_0)[_S248 + int(7)]) = int(0);
									*(&(kernelContext_37->globalParams_0->H_0)[_S248 + int(5)]) = args_2;
									*(&(kernelContext_37->globalParams_0->H_0)[_S248 + int(1)]) = cst_0;
									*(&(kernelContext_37->globalParams_0->H_0)[_S248 + int(3)]) = int(-1);

#line 1009
									cur_1 = _S248;

#line 1003
								} else {
#line 1003
									int32_t _S249 = alloc_0(int(10), kernelContext_37);

#line 1013
									*(&(kernelContext_37->globalParams_0->H_0)[_S249]) = rel_1;
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(1)]) = np_0;

#line 1014
									int32_t _S250 = key_copy_0(kernelContext_37);

									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(2)]) = _S250;
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(3)]) = *(&(kernelContext_37->globalParams_0->R_0)[int(4)]);
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(4)]) = int(0);
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(5)]) = int(0);
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(6)]) = int(0);
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(7)]) = int(0);
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(8)]) = int(0);
									*(&(kernelContext_37->globalParams_0->H_0)[_S249 + int(9)]) = *(&(kernelContext_37->globalParams_0->R_0)[int(3)]);
									*(&(kernelContext_37->globalParams_0->R_0)[int(3)]) = _S249;

#line 1024
									int32_t _S251 = alloc_0(ns_0 + int(1), kernelContext_37);

#line 1024
									int32_t _S252 = dup_state_0(cst_0, kernelContext_37);

#line 1024
									res_3 = int(0);

									for (;;) {
#line 1028
										if (res_3 < ns_0) {
#line 1028
											_S228 = (*(&(kernelContext_37->globalParams_0->R_0)[int(1)])) == int(0);

#line 1028
										} else {
#line 1028
											_S228 = false;

#line 1028
										}

#line 1028
										if (_S228) {
										} else {
#line 1028
											break;
										}

#line 1029
										if (res_3 < np_0) {
#line 1030
											*(&(kernelContext_37->globalParams_0->H_0)[_S251 + res_3]) = *(&(kernelContext_37->globalParams_0->H_0)[args_2 + res_3]);

#line 1029
										} else {
#line 1029
											int32_t _S253 = mk_0(int(1), kernelContext_37);

											int32_t _S254 = _S252 + int(1);

#line 1033
											*(&(kernelContext_37->globalParams_0->H_0)[_S253 + int(1)]) = *(&(kernelContext_37->globalParams_0->H_0)[_S254]);
											*(&(kernelContext_37->globalParams_0->H_0)[_S254]) = *(&(kernelContext_37->globalParams_0->H_0)[_S254]) + int(1);
											*(&(kernelContext_37->globalParams_0->H_0)[_S251 + res_3]) = _S253;

#line 1029
										}

#line 1029
										res_3 = res_3 + int(1);

#line 1028
									}

#line 1028
									int32_t _S255 = sn_0(int(9), kernelContext_37);

#line 1028
									int32_t _S256 = eval_0(body_0, _S251, _S252, kernelContext_37);

#line 1041
									*(&(kernelContext_37->globalParams_0->H_0)[_S255 + int(2)]) = _S256;
									*(&(kernelContext_37->globalParams_0->H_0)[_S255 + int(6)]) = _S249;
									*(&(kernelContext_37->globalParams_0->H_0)[_S255 + int(5)]) = args_2;

#line 1043
									cur_1 = _S255;

#line 1003
								}

#line 1001
							} else {
#line 1001
								int32_t _S257 = alloc_0(ns_0 + int(1), kernelContext_37);

#line 1001
								int32_t _S258 = dup_state_0(cst_0, kernelContext_37);

#line 1001
								res_3 = int(0);

#line 1050
								for (;;) {
#line 1050
									if (res_3 < ns_0) {
#line 1050
										_S228 = (*(&(kernelContext_37->globalParams_0->R_0)[int(1)])) == int(0);

#line 1050
									} else {
#line 1050
										_S228 = false;

#line 1050
									}

#line 1050
									if (_S228) {
									} else {
#line 1050
										break;
									}

#line 1051
									if (res_3 < np_0) {
#line 1052
										*(&(kernelContext_37->globalParams_0->H_0)[_S257 + res_3]) = *(&(kernelContext_37->globalParams_0->H_0)[args_2 + res_3]);

#line 1051
									} else {
#line 1051
										int32_t _S259 = mk_0(int(1), kernelContext_37);

										int32_t _S260 = _S258 + int(1);

#line 1055
										*(&(kernelContext_37->globalParams_0->H_0)[_S259 + int(1)]) = *(&(kernelContext_37->globalParams_0->H_0)[_S260]);
										*(&(kernelContext_37->globalParams_0->H_0)[_S260]) = *(&(kernelContext_37->globalParams_0->H_0)[_S260]) + int(1);
										*(&(kernelContext_37->globalParams_0->H_0)[_S257 + res_3]) = _S259;

#line 1051
									}

#line 1051
									res_3 = res_3 + int(1);

#line 1050
								}

#line 1050
								int32_t _S261 = eval_0(body_0, _S257, _S258, kernelContext_37);

#line 1050
								cur_1 = _S261;

#line 1001
							}

#line 992
						} else {
#line 992
							die_0(int(4), kernelContext_37);

#line 1065
							return int(24);
						}

#line 1065
						mode_3 = mode_2;

#line 1065
						res_3 = res_2;

#line 952
					}

#line 952
					sp_20 = sp_19;

#line 941
				}

#line 937
			}

#line 930
		} else {
#line 1071
			if (sp_19 == int(0)) {
#line 1072
				return res_2;
			}
			int32_t sp_21 = sp_19 - int(3);
			int32_t *_S262 = (&(kernelContext_37->globalParams_0->C_0)[sp_21]);

#line 1075
			int32_t fk_1 = *_S262;
			int32_t _S263 = sp_21 + int(1);

#line 1076
			int32_t node_0 = *(&(kernelContext_37->globalParams_0->C_0)[_S263]);
			int32_t _S264 = sp_21 + int(2);

#line 1077
			int32_t saved_0 = *(&(kernelContext_37->globalParams_0->C_0)[_S264]);

			int32_t ak_0 = *(&(kernelContext_37->globalParams_0->H_0)[res_2]);
			if ((*_S262) == int(4)) {
#line 1081
				if (ak_0 == int(1)) {
#line 1082
					int32_t *_S265 = (&(kernelContext_37->globalParams_0->H_0)[node_0 + int(3)]);

#line 1082
					mode_3 = int(0);

#line 1082
					cur_1 = *_S265;

#line 1082
					sp_20 = sp_21;

#line 1082
					res_3 = res_2;

#line 1081
				} else {
					if (ak_0 == int(7)) {
#line 1085
						int32_t _S266 = wait_resume_0(res_2, kernelContext_37);

						if (_S266 != int(0)) {
#line 1087
							int32_t _S267 = mplus_0(*(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(3)]), _S266, kernelContext_37);

#line 1087
							int32_t _S268 = imm_0(_S267, kernelContext_37);

#line 1087
							mode_3 = mode_2;

#line 1087
							cur_1 = cur_0;

#line 1087
							sp_20 = sp_21;

#line 1087
							res_3 = _S268;

#line 1087
						} else {
							int32_t _S269 = sp_21 + int(3);

#line 1090
							if (_S269 > (*(&(kernelContext_37->globalParams_0->R_0)[int(17)]))) {
#line 1090
								die_0(int(1), kernelContext_37);

								return int(24);
							}
							*(&(kernelContext_37->globalParams_0->C_0)[sp_21]) = int(20);
							*(&(kernelContext_37->globalParams_0->C_0)[_S263]) = node_0;
							*(&(kernelContext_37->globalParams_0->C_0)[_S264]) = res_2;

							int32_t *_S270 = (&(kernelContext_37->globalParams_0->H_0)[node_0 + int(3)]);

#line 1098
							mode_3 = int(0);

#line 1098
							cur_1 = *_S270;

#line 1098
							sp_20 = _S269;

#line 1098
							res_3 = res_2;

#line 1087
						}

#line 1085
					} else {
#line 1102
						if (ak_0 == int(3)) {
#line 1103
							if (((*(&(kernelContext_37->globalParams_0->R_0)[int(14)])) & int(1)) == int(0)) {
#line 1103
								int32_t _S271 = mplus_0(*(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(3)]), *(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]), kernelContext_37);

#line 1103
								int32_t _S272 = imm_0(_S271, kernelContext_37);

#line 1103
								res_3 = _S272;

#line 1103
							} else {
#line 1103
								int32_t _S273 = mplus_0(*(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]), *(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(3)]), kernelContext_37);

#line 1103
								int32_t _S274 = imm_0(_S273, kernelContext_37);

#line 1103
								res_3 = _S274;

#line 1103
							}

#line 1102
						} else {
#line 1102
							int32_t _S275 = sn_0(int(2), kernelContext_37);

#line 1110
							*(&(kernelContext_37->globalParams_0->H_0)[_S275 + int(1)]) = *(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(1)]);

#line 1110
							int32_t _S276 = mplus_0(*(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]), *(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(3)]), kernelContext_37);

							*(&(kernelContext_37->globalParams_0->H_0)[_S275 + int(2)]) = _S276;

#line 1112
							res_3 = _S275;

#line 1102
						}

#line 1102
						mode_3 = mode_2;

#line 1102
						cur_1 = cur_0;

#line 1102
						sp_20 = sp_21;

#line 1085
					}

#line 1081
				}

#line 1080
			} else {
#line 1118
				if (fk_1 == int(20)) {
#line 1119
					if (ak_0 == int(7)) {
#line 1119
						int32_t _S277 = wait_merge_0(res_2, saved_0, kernelContext_37);

#line 1119
						res_3 = _S277;

#line 1119
					} else {
						if (ak_0 == int(1)) {
#line 1122
							res_3 = saved_0;

#line 1122
						} else {
							if (ak_0 == int(3)) {
#line 1125
								int32_t _S278 = mplus_0(saved_0, *(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]), kernelContext_37);

#line 1125
								int32_t _S279 = imm_0(_S278, kernelContext_37);

#line 1125
								res_3 = _S279;

#line 1125
							} else {
#line 1125
								int32_t _S280 = sn_0(int(2), kernelContext_37);

								*(&(kernelContext_37->globalParams_0->H_0)[_S280 + int(1)]) = *(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(1)]);

#line 1129
								int32_t _S281 = mplus_0(*(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]), saved_0, kernelContext_37);

								*(&(kernelContext_37->globalParams_0->H_0)[_S280 + int(2)]) = _S281;

#line 1131
								res_3 = _S280;

#line 1125
							}

#line 1122
						}

#line 1119
					}

#line 1119
					mode_3 = mode_2;

#line 1119
					cur_1 = cur_0;

#line 1118
				} else {
#line 1137
					if (fk_1 == int(5)) {
#line 1138
						int32_t g_1 = *(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(4)]);
						int32_t f_2 = *(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(5)]);
						if (ak_0 == int(1)) {
#line 1140
							mode_3 = mode_2;

#line 1140
							cur_1 = cur_0;

#line 1140
							res_3 = int(24);

#line 1140
						} else {
							if (ak_0 == int(3)) {
#line 1143
								int32_t _S282 = bind_0(*(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]), g_1, f_2, kernelContext_37);

#line 1143
								int32_t _S283 = imm_0(_S282, kernelContext_37);

#line 1143
								mode_3 = mode_2;

#line 1143
								cur_1 = cur_0;

#line 1143
								res_3 = _S283;

#line 1143
							} else {
								if (ak_0 == int(7)) {
#line 1146
									int32_t _S284 = wait_resume_0(res_2, kernelContext_37);

									if (_S284 != int(0)) {
#line 1148
										int32_t _S285 = bind_0(_S284, g_1, f_2, kernelContext_37);

#line 1148
										int32_t _S286 = imm_0(_S285, kernelContext_37);

#line 1148
										res_3 = _S286;

#line 1148
									} else {
#line 1148
										int32_t _S287 = wait_map_0(res_2, int(5), g_1, f_2, int(0), kernelContext_37);

#line 1148
										res_3 = _S287;

#line 1148
									}

#line 1148
									mode_3 = mode_2;

#line 1148
									cur_1 = cur_0;

#line 1146
								} else {
#line 1146
									int32_t _S288 = eval_0(g_1, f_2, *(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(1)]), kernelContext_37);

#line 1146
									int32_t _S289 = bind_0(*(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]), g_1, f_2, kernelContext_37);

#line 1146
									int32_t _S290 = mplus_0(_S288, _S289, kernelContext_37);

#line 1146
									mode_3 = int(0);

#line 1146
									cur_1 = _S290;

#line 1146
									res_3 = res_2;

#line 1146
								}

#line 1143
							}

#line 1140
						}

#line 1137
					} else {
#line 1162
						if (ak_0 == int(1)) {
#line 1162
							mode_3 = mode_2;

#line 1162
							cur_1 = cur_0;

#line 1162
							res_3 = int(24);

#line 1162
						} else {
							if (ak_0 == int(3)) {
#line 1165
								int32_t _S291 = sn_0(int(9), kernelContext_37);

#line 1165
								cp_0(_S291, node_0, int(10), kernelContext_37);

								*(&(kernelContext_37->globalParams_0->H_0)[_S291 + int(2)]) = *(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]);

#line 1168
								int32_t _S292 = imm_0(_S291, kernelContext_37);

#line 1168
								mode_3 = mode_2;

#line 1168
								cur_1 = cur_0;

#line 1168
								res_3 = _S292;

#line 1165
							} else {
								if (ak_0 == int(7)) {
#line 1171
									int32_t _S293 = wait_resume_0(res_2, kernelContext_37);

									if (_S293 != int(0)) {
#line 1173
										int32_t _S294 = sn_0(int(9), kernelContext_37);

#line 1173
										cp_0(_S294, node_0, int(10), kernelContext_37);

										*(&(kernelContext_37->globalParams_0->H_0)[_S294 + int(2)]) = _S293;

#line 1176
										int32_t _S295 = imm_0(_S294, kernelContext_37);

#line 1176
										res_3 = _S295;

#line 1173
									} else {
#line 1173
										int32_t _S296 = wait_map_0(res_2, int(9), int(0), *(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(5)]), *(&(kernelContext_37->globalParams_0->H_0)[node_0 + int(6)]), kernelContext_37);

#line 1173
										res_3 = _S296;

#line 1173
									}

#line 1173
									mode_3 = mode_2;

#line 1173
									cur_1 = cur_0;

#line 1171
								} else {
#line 1171
									int32_t _S297 = sn_0(int(9), kernelContext_37);

#line 1171
									cp_0(_S297, node_0, int(10), kernelContext_37);

#line 1184
									*(&(kernelContext_37->globalParams_0->H_0)[_S297 + int(2)]) = *(&(kernelContext_37->globalParams_0->H_0)[res_2 + int(2)]);
									int32_t *_S298 = (&(kernelContext_37->globalParams_0->H_0)[node_0 + int(6)]);

#line 1185
									int32_t e_3 = *_S298;
									int32_t *_S299 = (&(kernelContext_37->globalParams_0->H_0)[*_S298 + int(1)]);

#line 1186
									int32_t n_7 = *_S299;
									int32_t *_S300 = (&(kernelContext_37->globalParams_0->H_0)[res_2 + int(1)]);

#line 1187
									int32_t ast_0 = *_S300;
									int32_t *_S301 = (&(kernelContext_37->globalParams_0->H_0)[*_S300]);

#line 1188
									int32_t asub_0 = *_S301;
									int32_t _S302 = node_0 + int(5);

#line 1189
									key_args_0(*(&(kernelContext_37->globalParams_0->H_0)[_S302]), *_S299, *_S301, kernelContext_37);

#line 1189
									sp_20 = int(0);

#line 1189
									kk_0 = int(0);

									for (;;) {
#line 1192
										int32_t _S303 = e_3 + int(7);

#line 1192
										_S220 = _S303;

#line 1192
										if (sp_20 < (*(&(kernelContext_37->globalParams_0->H_0)[_S303]))) {
#line 1192
											_S221 = kk_0 == int(0);

#line 1192
										} else {
#line 1192
											_S221 = false;

#line 1192
										}

#line 1192
										if (_S221) {
										} else {
#line 1192
											break;
										}

#line 1192
										int32_t _S304 = key_eq_0(*(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(5)]) + sp_20]), *(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(6)]) + sp_20]), kernelContext_37);

#line 1192
										sp_20 = sp_20 + int(1);

#line 1192
										kk_0 = _S304;

#line 1192
									}

									if (kk_0 == int(1)) {
#line 1196
										mode_3 = int(0);

#line 1196
										cur_1 = _S297;

#line 1196
										res_3 = res_2;

#line 1196
									} else {
										int32_t _S305 = e_3 + int(8);

#line 1200
										if ((*(&(kernelContext_37->globalParams_0->H_0)[_S220])) == (*(&(kernelContext_37->globalParams_0->H_0)[_S305]))) {
#line 1201
											if ((*(&(kernelContext_37->globalParams_0->H_0)[_S305])) != int(0)) {
#line 1201
												mode_3 = *(&(kernelContext_37->globalParams_0->H_0)[_S305]) * int(2);

#line 1201
											} else {
#line 1201
												mode_3 = int(8);

#line 1201
											}
											if (n_7 != int(0)) {
#line 1202
												cur_1 = n_7;

#line 1202
											} else {
#line 1202
												cur_1 = int(1);

#line 1202
											}

#line 1202
											int32_t _S306 = alloc_0(mode_3 * cur_1, kernelContext_37);

#line 1202
											int32_t _S307 = alloc_0(mode_3, kernelContext_37);

#line 1202
											int32_t _S308 = alloc_0(mode_3, kernelContext_37);

#line 1202
											res_3 = int(0);

#line 1207
											for (;;) {
#line 1207
												if (res_3 < (*(&(kernelContext_37->globalParams_0->H_0)[_S220]) * n_7)) {
#line 1207
													_S222 = (*(&(kernelContext_37->globalParams_0->R_0)[int(1)])) == int(0);

#line 1207
												} else {
#line 1207
													_S222 = false;

#line 1207
												}

#line 1207
												if (_S222) {
												} else {
#line 1207
													break;
												}

#line 1208
												*(&(kernelContext_37->globalParams_0->H_0)[_S306 + res_3]) = *(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(4)]) + res_3]);

#line 1208
												res_3 = res_3 + int(1);

#line 1207
											}

#line 1207
											int32_t i_13 = int(0);

#line 1212
											for (;;) {
#line 1212
												if (i_13 < (*(&(kernelContext_37->globalParams_0->H_0)[_S220]))) {
#line 1212
													_S223 = (*(&(kernelContext_37->globalParams_0->R_0)[int(1)])) == int(0);

#line 1212
												} else {
#line 1212
													_S223 = false;

#line 1212
												}

#line 1212
												if (_S223) {
												} else {
#line 1212
													break;
												}

#line 1213
												*(&(kernelContext_37->globalParams_0->H_0)[_S307 + i_13]) = *(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(5)]) + i_13]);
												*(&(kernelContext_37->globalParams_0->H_0)[_S308 + i_13]) = *(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(6)]) + i_13]);

#line 1214
												i_13 = i_13 + int(1);

#line 1212
											}

#line 1217
											*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(4)]) = _S306;
											*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(5)]) = _S307;
											*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(6)]) = _S308;
											*(&(kernelContext_37->globalParams_0->H_0)[_S305]) = mode_3;

#line 1200
										}

#line 1200
										int32_t _S309 = key_copy_0(kernelContext_37);

#line 1223
										*(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(5)]) + *(&(kernelContext_37->globalParams_0->H_0)[_S220])]) = _S309;
										*(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(6)]) + *(&(kernelContext_37->globalParams_0->H_0)[_S220])]) = *(&(kernelContext_37->globalParams_0->R_0)[int(4)]);
										*(&(kernelContext_37->globalParams_0->R_0)[int(6)]) = int(0);

#line 1225
										res_3 = int(0);

										for (;;) {
#line 1227
											if (res_3 < n_7) {
#line 1227
												_S222 = (*(&(kernelContext_37->globalParams_0->R_0)[int(1)])) == int(0);

#line 1227
											} else {
#line 1227
												_S222 = false;

#line 1227
											}

#line 1227
											if (_S222) {
											} else {
#line 1227
												break;
											}

#line 1227
											int32_t _S310 = copy_term_0(*(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[_S302]) + res_3]), asub_0, ast_0, int(1), kernelContext_37);

											*(&(kernelContext_37->globalParams_0->H_0)[*(&(kernelContext_37->globalParams_0->H_0)[e_3 + int(4)]) + *(&(kernelContext_37->globalParams_0->H_0)[_S220]) * n_7 + res_3]) = _S310;

#line 1229
											res_3 = res_3 + int(1);

#line 1227
										}

#line 1232
										*(&(kernelContext_37->globalParams_0->H_0)[_S220]) = *(&(kernelContext_37->globalParams_0->H_0)[_S220]) + int(1);

#line 1232
										int32_t _S311 = sn_0(int(2), kernelContext_37);

										*(&(kernelContext_37->globalParams_0->H_0)[_S311 + int(1)]) = ast_0;
										*(&(kernelContext_37->globalParams_0->H_0)[_S311 + int(2)]) = _S297;

#line 1235
										mode_3 = mode_2;

#line 1235
										cur_1 = cur_0;

#line 1235
										res_3 = _S311;

#line 1196
									}

#line 1171
								}

#line 1165
							}

#line 1162
						}

#line 1137
					}

#line 1118
				}

#line 1118
				sp_20 = sp_21;

#line 1080
			}

#line 930
		}

#line 930
		mode_2 = mode_3;

#line 930
		cur_0 = cur_1;

#line 930
		sp_19 = sp_20;

#line 930
		res_2 = res_3;

#line 929
	}

#line 1246
	return int(24);
}

#line 1429
void _main_0(void *_S312, void *entryPointParams_0, void *globalParams_1) {
#line 1429
	KernelContext_0 kernelContext_38;

#line 1429
	(&kernelContext_38)->globalParams_0 = (slang_bit_cast<GlobalParams_0 *>(globalParams_1));
	int32_t *_S313 = (&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(7)]);

#line 1430
	int32_t cmd_0 = *_S313;

#line 1430
	int32_t i_14;

#line 1430
	bool _S314;
	if ((*_S313) == int(1)) {
#line 1432
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(0)]) = *(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(8)]);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(1)]) = int(0);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(2)]) = int(200000000);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(24)]) = int(0);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(3)]) = int(0);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(4)]) = int(0);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(5)]) = int(0);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(6)]) = int(0);

#line 1439
		i_14 = int(0);

		for (;;) {
#line 1441
			if (i_14 < int(64)) {
			} else {
#line 1441
				break;
			}

#line 1442
			*(&((&kernelContext_38)->globalParams_0->H_0)[i_14]) = int(0);

#line 1442
			i_14 = i_14 + int(1);

#line 1441
		}

		*(&((&kernelContext_38)->globalParams_0->H_0)[int(16)]) = int(6);
		*(&((&kernelContext_38)->globalParams_0->H_0)[int(24)]) = int(1);
		*(&((&kernelContext_38)->globalParams_0->H_0)[int(40)]) = int(1);
		int32_t *_S315 = (&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(34)]);

#line 1448
		int32_t _S316 = alloc_0(*(&((&kernelContext_38)->globalParams_0->W_0)[int(3)]) + int(1), &kernelContext_38);

#line 1448
		*_S315 = _S316;

#line 1448
		i_14 = int(0);

		for (;;) {
#line 1450
			if (i_14 < (*(&((&kernelContext_38)->globalParams_0->W_0)[int(3)]))) {
#line 1450
				_S314 = (*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(1)])) == int(0);

#line 1450
			} else {
#line 1450
				_S314 = false;

#line 1450
			}

#line 1450
			if (_S314) {
			} else {
#line 1450
				break;
			}

#line 1450
			int32_t _S317 = konst_new_0(i_14, &kernelContext_38);

			*(&((&kernelContext_38)->globalParams_0->H_0)[*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(34)]) + i_14]) = _S317;

#line 1452
			i_14 = i_14 + int(1);

#line 1450
		}

#line 1450
		int32_t _S318 = alloc_0(int(4), &kernelContext_38);

#line 1456
		*(&((&kernelContext_38)->globalParams_0->H_0)[_S318]) = int(40);
		*(&((&kernelContext_38)->globalParams_0->H_0)[_S318 + int(1)]) = int(0);
		*(&((&kernelContext_38)->globalParams_0->H_0)[_S318 + int(2)]) = int(0);
		*(&((&kernelContext_38)->globalParams_0->H_0)[_S318 + int(3)]) = int(0);
		*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(12)]) = _S318;

#line 1431
	} else {
#line 1462
		if (cmd_0 == int(5)) {
#line 1462
			reroot_0(*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(8)]), &kernelContext_38);

#line 1462
		} else {
			if (cmd_0 == int(6)) {
#line 1466
				*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(24)]) = int(1);
				*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(28)]) = int(0);
				*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(29)]) = int(0);
				*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(26)]) = int(0);
				*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(27)]) = int(0);
				int32_t *_S319 = (&((&kernelContext_38)->globalParams_0->W_0)[int(6)]);

#line 1471
				int32_t ns_1 = *_S319;

#line 1471
				int32_t _S320 = alloc_0(*_S319 + int(1), &kernelContext_38);

#line 1471
				i_14 = int(0);

				for (;;) {
#line 1474
					if (i_14 < ns_1) {
#line 1474
						_S314 = (*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(1)])) == int(0);

#line 1474
					} else {
#line 1474
						_S314 = false;

#line 1474
					}

#line 1474
					if (_S314) {
					} else {
#line 1474
						break;
					}

#line 1474
					int32_t _S321 = mk_0(int(1), &kernelContext_38);

					*(&((&kernelContext_38)->globalParams_0->H_0)[_S321 + int(1)]) = i_14;
					*(&((&kernelContext_38)->globalParams_0->H_0)[_S320 + i_14]) = _S321;

#line 1477
					i_14 = i_14 + int(1);

#line 1474
				}

#line 1480
				*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(30)]) = _S320;
				int32_t *_S322 = (&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(25)]);

#line 1481
				int32_t _S323 = push_0(*(&((&kernelContext_38)->globalParams_0->W_0)[int(7)]), int(0), &kernelContext_38);

#line 1481
				*_S322 = _S323;

#line 1481
				int32_t _S324 = dfs_0(int(0), &kernelContext_38);

#line 1465
			} else {
#line 1484
				if (cmd_0 == int(7)) {
#line 1484
					int32_t _S325 = dfs_0(int(1), &kernelContext_38);

#line 1484
				} else {
					if (cmd_0 == int(2)) {
#line 1487
						int32_t _S326 = sn_0(int(6), &kernelContext_38);

						*(&((&kernelContext_38)->globalParams_0->H_0)[_S326 + int(4)]) = *(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(8)]);
						*(&((&kernelContext_38)->globalParams_0->H_0)[_S326 + int(5)]) = *(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(9)]);
						*(&((&kernelContext_38)->globalParams_0->H_0)[_S326 + int(1)]) = *(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(10)]);
						int32_t *_S327 = (&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(13)]);

#line 1492
						int32_t _S328 = imm_0(_S326, &kernelContext_38);

#line 1492
						*_S327 = _S328;

#line 1487
					} else {
#line 1494
						if (cmd_0 == int(3)) {
#line 1495
							int32_t _S329 = *(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(13)]);
							*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(11)]) = int(0);

#line 1496
							i_14 = int(1);

#line 1496
							int32_t s_8 = _S329;

							for (;;) {
#line 1498
								if (i_14 == int(1)) {
#line 1498
									_S314 = (*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(1)])) == int(0);

#line 1498
								} else {
#line 1498
									_S314 = false;

#line 1498
								}

#line 1498
								if (_S314) {
								} else {
#line 1498
									break;
								}

#line 1498
								int32_t _S330 = whnf_0(s_8, &kernelContext_38);

								int32_t *_S331 = (&((&kernelContext_38)->globalParams_0->H_0)[_S330]);

#line 1500
								int32_t k_5 = *_S331;

#line 1500
								int32_t go_2;

#line 1500
								int32_t s_9;
								if ((*_S331) == int(1)) {
#line 1501
									go_2 = int(0);

#line 1501
									s_9 = _S330;

#line 1501
								} else {
									if (k_5 == int(3)) {
#line 1505
										int32_t *_S332 = (&((&kernelContext_38)->globalParams_0->H_0)[_S330 + int(2)]);

#line 1505
										go_2 = i_14;

#line 1505
										s_9 = *_S332;

#line 1504
									} else {
										if (k_5 == int(7)) {
#line 1507
											int32_t _S333 = wait_resume_0(_S330, &kernelContext_38);

											if (_S333 == int(0)) {
#line 1509
												go_2 = int(0);

#line 1509
												s_9 = _S330;

#line 1509
											} else {
#line 1509
												go_2 = i_14;

#line 1509
												s_9 = _S333;

#line 1509
											}

#line 1507
										} else {
#line 1515
											*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(12)]) = *(&((&kernelContext_38)->globalParams_0->H_0)[_S330 + int(1)]);
											*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(13)]) = *(&((&kernelContext_38)->globalParams_0->H_0)[_S330 + int(2)]);
											*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(11)]) = int(1);

#line 1517
											go_2 = int(0);

#line 1517
											s_9 = _S330;

#line 1507
										}

#line 1504
									}

#line 1501
								}

#line 1501
								i_14 = go_2;

#line 1501
								s_8 = s_9;

#line 1498
							}

#line 1494
						} else {
#line 1524
							int32_t sub_5 = *(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(10)]);
							int32_t *_S334 = (&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(11)]);

#line 1525
							int32_t _S335 = unify_0(*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(8)]), *(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(9)]), &sub_5, &kernelContext_38);

#line 1525
							*_S334 = _S335;
							*(&((slang_bit_cast<GlobalParams_0 *>(globalParams_1))->R_0)[int(10)]) = sub_5;

#line 1494
						}

#line 1487
					}

#line 1484
				}

#line 1465
			}

#line 1462
		}

#line 1431
	}

#line 1533
	return;
}

// [numthreads(1, 1, 1)]
SLANG_PRELUDE_EXPORT
void main_0_Thread(ComputeThreadVaryingInput *varyingInput, void *entryPointParams, void *globalParams) {
	_main_0(varyingInput, entryPointParams, globalParams);
}
// [numthreads(1, 1, 1)]
SLANG_PRELUDE_EXPORT
void main_0_Group(ComputeVaryingInput *varyingInput, void *entryPointParams, void *globalParams) {
	ComputeThreadVaryingInput threadInput = {};
	threadInput.groupID = varyingInput->startGroupID;
	_main_0(&threadInput, entryPointParams, globalParams);
}
// [numthreads(1, 1, 1)]
SLANG_PRELUDE_EXPORT
void main_0(ComputeVaryingInput *varyingInput, void *entryPointParams, void *globalParams) {
	ComputeVaryingInput vi = *varyingInput;
	ComputeVaryingInput groupVaryingInput = {};
	for (uint32_t z = vi.startGroupID.z; z < vi.endGroupID.z; ++z) {
		groupVaryingInput.startGroupID.z = z;
		for (uint32_t y = vi.startGroupID.y; y < vi.endGroupID.y; ++y) {
			groupVaryingInput.startGroupID.y = y;
			for (uint32_t x = vi.startGroupID.x; x < vi.endGroupID.x; ++x) {
				groupVaryingInput.startGroupID.x = x;
				main_0_Group(&groupVaryingInput, entryPointParams, globalParams);
			}
		}
	}
}
