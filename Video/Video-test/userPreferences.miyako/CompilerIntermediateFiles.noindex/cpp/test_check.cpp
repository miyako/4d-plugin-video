extern Txt KFAIL_20;
extern Txt Kcount;
extern Txt Kfailed;
extern Txt Ktest;
Asm4d_Proc proc_OUT;
extern unsigned char D_proc_TEST__CHECK[];
void proc_TEST__CHECK( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_TEST__CHECK);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj l__4D__auto__mutex__0;
		{
			Obj t0;
			c.f.fLine=2;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Variant t1;
			if (g->GetMember(ctx,t0.cv(),Ktest.cv(),t1.cv())) goto _0;
			Obj t2;
			if (g->Call(ctx,(PCV[]){t2.cv(),t1.cv()},1,1529)) goto _0;
			l__4D__auto__mutex__0=t2.get();
		}
		{
			Obj t3;
			c.f.fLine=3;
			if (g->Call(ctx,(PCV[]){t3.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Variant t4;
			if (g->GetMember(ctx,t3.cv(),Ktest.cv(),t4.cv())) goto _0;
			Obj t5;
			if (g->Call(ctx,(PCV[]){t5.cv()},0,1525)) goto _0;
			Variant t6;
			if (g->GetMember(ctx,t5.cv(),Ktest.cv(),t6.cv())) goto _0;
			Variant t7;
			if (g->GetMember(ctx,t6.cv(),Kcount.cv(),t7.cv())) goto _0;
			Variant t8;
			if (g->OperationOnAny(ctx,0,t7.cv(),Num(1).cv(),t8.cv())) goto _0;
			if (g->SetMember(ctx,t4.cv(),Kcount.cv(),t8.cv())) goto _0;
		}
		{
			Bool t9;
			c.f.fLine=4;
			t9=Parm<Bool>(inParams,1).get();
			Bool t10;
			t10=!(t9.get());
			if (!(t10.get())) goto _2;
		}
		{
			Obj t11;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t11.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Variant t12;
			if (g->GetMember(ctx,t11.cv(),Ktest.cv(),t12.cv())) goto _0;
			Obj t13;
			if (g->Call(ctx,(PCV[]){t13.cv()},0,1525)) goto _0;
			Variant t14;
			if (g->GetMember(ctx,t13.cv(),Ktest.cv(),t14.cv())) goto _0;
			Variant t15;
			if (g->GetMember(ctx,t14.cv(),Kfailed.cv(),t15.cv())) goto _0;
			Variant t16;
			if (g->OperationOnAny(ctx,0,t15.cv(),Num(1).cv(),t16.cv())) goto _0;
			if (g->SetMember(ctx,t12.cv(),Kfailed.cv(),t16.cv())) goto _0;
		}
_2:
		{
			Obj t17;
			l__4D__auto__mutex__0=t17.get();
		}
		{
			Bool t18;
			c.f.fLine=8;
			t18=Parm<Bool>(inParams,1).get();
			Bool t19;
			t19=!(t18.get());
			if (!(t19.get())) goto _3;
		}
		{
			Txt t20;
			g->AddString(KFAIL_20.get(),Parm<Txt>(inParams,2).get(),t20.get());
			c.f.fLine=9;
			proc_OUT(glob,ctx,1,1,(PCV[]){t20.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_3:
_0:
_1:
;
	}

}
