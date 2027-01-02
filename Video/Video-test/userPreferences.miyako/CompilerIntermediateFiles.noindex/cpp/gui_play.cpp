extern Txt KPASS;
extern Txt KPlayer;
extern Txt KcloseOnEnd;
extern Txt Kcount;
extern Txt Kfailed;
extern Txt Kgui__play_2Etxt;
extern Txt Kmovie;
extern Txt Kprofile;
extern Txt Kquick;
extern Txt Ktest;
Asm4d_Proc proc_OUT;
extern unsigned char D_proc_GUI__PLAY[];
void proc_GUI__PLAY( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_GUI__PLAY);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj l__4D__auto__mutex__0;
		Long lw;
		Obj lf;
		{
			Obj t0;
			c.f.fLine=4;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Obj t1;
			if (g->Call(ctx,(PCV[]){t1.cv(),t0.cv()},1,1529)) goto _0;
			l__4D__auto__mutex__0=t1.get();
		}
		{
			Obj t2;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t2.cv()},0,1525)) goto _0;
			g->Check(ctx);
			Obj t3;
			if (g->Call(ctx,(PCV[]){t3.cv(),Kcount.cv(),Long(0).cv(),Kfailed.cv(),Long(0).cv()},4,1526)) goto _0;
			if (g->SetMember(ctx,t2.cv(),Ktest.cv(),t3.cv())) goto _0;
		}
		{
			Obj t4;
			l__4D__auto__mutex__0=t4.get();
		}
		{
			Txt t5;
			c.f.fLine=7;
			if (g->Call(ctx,(PCV[]){t5.cv()},0,486)) goto _0;
			g->Check(ctx);
			Txt t6;
			g->AddString(t5.get(),Kgui__play_2Etxt.get(),t6.get());
			Txt t7;
			if (g->Call(ctx,(PCV[]){t7.cv(),t6.cv()},1,1236)) goto _0;
			Bool t8;
			t8=Bool(0).get();
			Bool t9;
			t9=Bool(1).get();
			Bool t10;
			t10=Bool(0).get();
			Obj t11;
			if (g->Call(ctx,(PCV[]){t11.cv(),Kmovie.cv(),t7.cv(),Kquick.cv(),t10.cv(),Kprofile.cv(),t9.cv(),KcloseOnEnd.cv(),t8.cv()},8,1471)) goto _0;
			lf=t11.get();
		}
		{
			Long t12;
			c.f.fLine=8;
			if (g->Call(ctx,(PCV[]){t12.cv(),KPlayer.cv(),Long(8).cv(),Long(200).cv(),Long(120).cv()},4,675)) goto _0;
			g->Check(ctx);
			lw=t12.get();
		}
		c.f.fLine=9;
		if (g->Call(ctx,(PCV[]){nullptr,Long(40).cv(),Long(80).cv(),Long(1320).cv(),Long(800).cv(),lw.cv()},5,444)) goto _0;
		g->Check(ctx);
		c.f.fLine=10;
		if (g->Call(ctx,(PCV[]){nullptr,KPlayer.cv(),lf.cv()},2,40)) goto _0;
		g->Check(ctx);
		c.f.fLine=11;
		if (g->Call(ctx,(PCV[]){nullptr,lw.cv()},1,154)) goto _0;
		g->Check(ctx);
		{
			Txt t13;
			t13=KPASS.get();
			c.f.fLine=12;
			proc_OUT(glob,ctx,1,1,(PCV[]){t13.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=13;
		if (g->Call(ctx,(PCV[]){nullptr},0,291)) goto _0;
		g->Check(ctx);
_0:
_1:
;
	}

}
