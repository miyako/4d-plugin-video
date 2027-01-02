extern Txt K;
extern Txt K_20;
extern Txt K_20_20event_20;
extern Txt K_20after_3D;
extern Txt K_20code_3D;
extern Txt K_20seq_3D;
extern Txt K_20state_3D;
extern Txt K_20t_3D;
extern Txt K_23_230_2E000;
extern Txt KcloseOnEnd;
extern Txt Kcode;
extern Txt Kended;
extern Txt Klog;
extern Txt Kmark;
extern Txt Kmessage;
extern Txt Kms_20process_3D;
extern Txt Kpush;
extern Txt Ksequence;
extern Txt Kstate;
extern Txt Ktime;
extern Txt KtimeEvents;
Asm4d_Proc proc_OUT;
extern unsigned char D_proc_GUI__EVENT[];
void proc_GUI__EVENT( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_GUI__EVENT);
	if (!ctx->doingAbort && c.f.fLine==0) {
		{
			Bool t0;
			c.f.fLine=2;
			t0=g->CompareString(ctx,Parm<Txt>(inParams,2).get(),Ktime.get())==0;
			if (!(t0.get())) goto _2;
		}
		{
			Obj t1;
			c.f.fLine=3;
			if (g->Call(ctx,(PCV[]){t1.cv()},0,1466)) goto _0;
			Obj t2;
			if (g->Call(ctx,(PCV[]){t2.cv()},0,1466)) goto _0;
			Variant t3;
			if (g->GetMember(ctx,t2.cv(),KtimeEvents.cv(),t3.cv())) goto _0;
			Variant t4;
			if (g->OperationOnAny(ctx,0,t3.cv(),Num(1).cv(),t4.cv())) goto _0;
			if (g->SetMember(ctx,t1.cv(),KtimeEvents.cv(),t4.cv())) goto _0;
		}
		asm volatile("");
		goto _3;
_2:
		{
			Obj t5;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t5.cv()},0,1466)) goto _0;
			Variant t6;
			if (g->GetMember(ctx,t5.cv(),Klog.cv(),t6.cv())) goto _0;
			if (g->Call(ctx,(PCV[]){nullptr,t6.cv(),Kpush.cv(),Parm<Txt>(inParams,2).cv()},3,1500)) goto _0;
			g->Check(ctx);
		}
		{
			Txt t7;
			g->AddString(K_20_20event_20.get(),Parm<Txt>(inParams,2).get(),t7.get());
			Txt t8;
			g->AddString(t7.get(),K_20t_3D.get(),t8.get());
			Variant t9;
			c.f.fLine=6;
			if (g->GetMember(ctx,Parm<Obj>(inParams,3).cv(),Ktime.cv(),t9.cv())) goto _0;
			Txt t10;
			if (g->Call(ctx,(PCV[]){t10.cv(),t9.cv(),K_23_230_2E000.cv()},2,10)) goto _0;
			Txt t11;
			g->AddString(t8.get(),t10.get(),t11.get());
			Txt t12;
			g->AddString(t11.get(),K_20state_3D.get(),t12.get());
			Variant t13;
			if (g->GetMember(ctx,Parm<Obj>(inParams,3).cv(),Kstate.cv(),t13.cv())) goto _0;
			Txt t14;
			if (g->Call(ctx,(PCV[]){t14.cv(),t13.cv()},1,10)) goto _0;
			Txt t15;
			g->AddString(t12.get(),t14.get(),t15.get());
			Txt t16;
			g->AddString(t15.get(),K_20seq_3D.get(),t16.get());
			Variant t17;
			if (g->GetMember(ctx,Parm<Obj>(inParams,3).cv(),Ksequence.cv(),t17.cv())) goto _0;
			Txt t18;
			if (g->Call(ctx,(PCV[]){t18.cv(),t17.cv()},1,10)) goto _0;
			Txt t19;
			g->AddString(t16.get(),t18.get(),t19.get());
			Txt t20;
			g->AddString(t19.get(),K_20after_3D.get(),t20.get());
			Long t21;
			if (g->Call(ctx,(PCV[]){t21.cv()},0,459)) goto _0;
			Obj t22;
			if (g->Call(ctx,(PCV[]){t22.cv()},0,1466)) goto _0;
			Variant t23;
			if (g->GetMember(ctx,t22.cv(),Kmark.cv(),t23.cv())) goto _0;
			Variant t24;
			if (g->OperationOnAny(ctx,1,t21.cv(),t23.cv(),t24.cv())) goto _0;
			Txt t25;
			if (g->Call(ctx,(PCV[]){t25.cv(),t24.cv()},1,10)) goto _0;
			Txt t26;
			g->AddString(t20.get(),t25.get(),t26.get());
			Txt t27;
			g->AddString(t26.get(),Kms_20process_3D.get(),t27.get());
			Long t28;
			if (g->Call(ctx,(PCV[]){t28.cv()},0,322)) goto _0;
			g->Check(ctx);
			Txt t29;
			if (g->Call(ctx,(PCV[]){t29.cv(),t28.cv()},1,10)) goto _0;
			Txt t30;
			g->AddString(t27.get(),t29.get(),t30.get());
			Variant t31;
			if (g->GetMember(ctx,Parm<Obj>(inParams,3).cv(),Kcode.cv(),t31.cv())) goto _0;
			Bool t32;
			if (g->OperationOnAny(ctx,7,t31.cv(),Value_null().cv(),t32.cv())) goto _0;
			Variant t33;
			if (!(t32.get())) goto _4;
			{
				{
					Variant t34;
					if (g->GetMember(ctx,Parm<Obj>(inParams,3).cv(),Kcode.cv(),t34.cv())) goto _0;
					Txt t35;
					if (g->Call(ctx,(PCV[]){t35.cv(),t34.cv()},1,10)) goto _0;
					Txt t36;
					g->AddString(K_20code_3D.get(),t35.get(),t36.get());
					Txt t37;
					g->AddString(t36.get(),K_20.get(),t37.get());
					Variant t38;
					if (g->GetMember(ctx,Parm<Obj>(inParams,3).cv(),Kmessage.cv(),t38.cv())) goto _0;
					Variant t39;
					if (g->OperationOnAny(ctx,0,t37.cv(),t38.cv(),t39.cv())) goto _0;
					if (!g->SetValue(ctx,(PCV[]){t39.cv(),t33.cv(),nullptr})) goto _0;
					asm volatile("");
					goto _5;
				}
			}
_4:
			{
				{
					Txt t40;
					t40=K.get();
					if (!g->SetValue(ctx,(PCV[]){t40.cv(),t33.cv(),nullptr})) goto _0;
				}
			}
_5:
			Variant t41;
			if (g->OperationOnAny(ctx,0,t30.cv(),t33.cv(),t41.cv())) goto _0;
			Txt t42;
			if (!g->GetValue(ctx,(PCV[]){t42.cv(),t41.cv(),nullptr})) goto _0;
			proc_OUT(glob,ctx,1,1,(PCV[]){t42.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_3:
		{
			Bool t43;
			c.f.fLine=8;
			t43=g->CompareString(ctx,Parm<Txt>(inParams,2).get(),Kended.get())==0;
			Obj t44;
			if (g->Call(ctx,(PCV[]){t44.cv()},0,1466)) goto _0;
			Variant t45;
			if (g->GetMember(ctx,t44.cv(),KcloseOnEnd.cv(),t45.cv())) goto _0;
			Variant t46;
			if (g->OperationOnAny(ctx,8,t43.cv(),t45.cv(),t46.cv())) goto _0;
			Bool t47;
			if (!g->GetValue(ctx,(PCV[]){t47.cv(),t46.cv(),nullptr})) goto _0;
			if (!(t47.get())) goto _6;
		}
		c.f.fLine=9;
		if (g->Call(ctx,(PCV[]){nullptr},0,270)) goto _0;
		g->Check(ctx);
_6:
_0:
_1:
;
	}

}
