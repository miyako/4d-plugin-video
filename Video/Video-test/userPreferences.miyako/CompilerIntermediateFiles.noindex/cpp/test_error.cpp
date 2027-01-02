extern int32_t vERROR_20LINE;
extern int32_t vERROR_20METHOD;
extern Txt K4D_20ERROR_20;
extern Txt K_20;
extern Txt K_20_20in_20;
extern Txt K_20line_20;
extern Txt KerrCode;
extern Txt Kmessage;
Asm4d_Proc proc_OUT;
extern unsigned char D_proc_TEST__ERROR[];
void proc_TEST__ERROR( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_TEST__ERROR);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj l__4D__auto__iter__0;
		Obj le;
		{
			Col t0;
			c.f.fLine=2;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,1799)) goto _0;
			g->Check(ctx);
			Ref t1;
			t1.setLocalRef(ctx,le.cv());
			Obj t2;
			if (g->Call(ctx,(PCV[]){t2.cv(),t1.cv(),t0.cv()},2,1795)) goto _0;
			l__4D__auto__iter__0=t2.get();
		}
_2:
		{
			Bool t3;
			if (g->Call(ctx,(PCV[]){t3.cv(),l__4D__auto__iter__0.cv()},1,1796)) goto _0;
			if (!(t3.get())) goto _3;
		}
		{
			Variant t4;
			c.f.fLine=3;
			if (g->GetMember(ctx,le.cv(),KerrCode.cv(),t4.cv())) goto _0;
			Txt t5;
			if (g->Call(ctx,(PCV[]){t5.cv(),t4.cv()},1,10)) goto _0;
			Txt t6;
			g->AddString(K4D_20ERROR_20.get(),t5.get(),t6.get());
			Txt t7;
			g->AddString(t6.get(),K_20.get(),t7.get());
			Variant t8;
			if (g->GetMember(ctx,le.cv(),Kmessage.cv(),t8.cv())) goto _0;
			Txt t9;
			if (g->Call(ctx,(PCV[]){t9.cv(),t8.cv()},1,10)) goto _0;
			Txt t10;
			g->AddString(t7.get(),t9.get(),t10.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t10.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_3:
		{
			Obj t11;
			l__4D__auto__iter__0=t11.get();
		}
		{
			Txt t12;
			g->AddString(K_20_20in_20.get(),Var<Txt>(ctx,vERROR_20METHOD).get(),t12.get());
			Txt t13;
			g->AddString(t12.get(),K_20line_20.get(),t13.get());
			Txt t14;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t14.cv(),Var<Long>(ctx,vERROR_20LINE).cv()},1,10)) goto _0;
			Txt t15;
			g->AddString(t13.get(),t14.get(),t15.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t15.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=6;
		if (g->Call(ctx,(PCV[]){nullptr},0,291)) goto _0;
		g->Check(ctx);
_0:
_1:
;
	}

}
