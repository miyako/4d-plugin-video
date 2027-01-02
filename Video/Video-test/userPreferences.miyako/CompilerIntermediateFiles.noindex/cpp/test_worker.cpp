extern Txt Kcleanup;
extern Txt Kencoder;
extern Txt Kerror;
extern Txt Kheight;
extern Txt Kpreemptive;
extern Txt Ktimeout;
extern Txt Ktitle;
extern Txt Ktrigger;
extern Txt Kwidth;
extern unsigned char D_proc_TEST__WORKER[];
void proc_TEST__WORKER( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_TEST__WORKER);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Obj l__4D__auto__mutex__0;
		Long lh;
		Long lw;
		Pic lposter;
		Obj linfo;
		Num ltime;
		Txt lname;
		Long lmode;
		Long lstate;
		Long lerr;
		Long la;
		{
			Long t0;
			c.f.fLine=9;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,2).cv(),t0.cv()},0)) goto _0;
			g->Check(ctx);
			la=t0.get();
		}
		{
			Obj t1;
			c.f.fLine=10;
			if (g->Call(ctx,(PCV[]){t1.cv(),Ktimeout.cv(),Long(10).cv()},2,1471)) goto _0;
			g->Check(ctx);
			Txt t2;
			t2=Parm<Txt>(inParams,1).get();
			Long t3;
			t3=la.get();
			Long t4;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t4.cv(),t3.cv(),la.cv(),(CV*)9,t2.cv(),Parm<Txt>(inParams,1).cv(),(CV*)33,t1.cv(),nullptr,(CV*)38},3)) goto _0;
			lerr=t4.get();
		}
		{
			Long t5;
			t5=180;
			Long t6;
			t6=320;
			Num t7;
			t7=0x1.028f5c28f5c29p+0;
			Long t8;
			t8=la.get();
			Pic t9;
			c.f.fLine=11;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,45).cv(),t9.cv(),t8.cv(),la.cv(),(CV*)9,t7.cv(),nullptr,(CV*)65537,t6.cv(),nullptr,(CV*)9,t5.cv(),nullptr,(CV*)9},4)) goto _0;
			g->Check(ctx);
			lposter=t9.get();
		}
		{
			Ref t10;
			t10.setLocalRef(ctx,lh.cv());
			Ref t11;
			t11.setLocalRef(ctx,lw.cv());
			c.f.fLine=12;
			if (g->Call(ctx,(PCV[]){nullptr,lposter.cv(),t11.cv(),t10.cv()},3,457)) goto _0;
			g->Check(ctx);
		}
		{
			Long t12;
			c.f.fLine=13;
			if (g->Call(ctx,(PCV[]){t12.cv()},0,322)) goto _0;
			g->Check(ctx);
			Obj t13;
			if (g->Call(ctx,(PCV[]){t13.cv(),t12.cv()},1,1843)) goto _0;
			linfo=t13.get();
		}
		c.f.fLine=14;
		{
			Obj t14;
			if (g->Call(ctx,(PCV[]){t14.cv(),Parm<Obj>(inParams,2).cv()},1,1529)) goto _0;
			g->Check(ctx);
			l__4D__auto__mutex__0=t14.get();
		}
		c.f.fLine=15;
		if (g->SetMember(ctx,Parm<Obj>(inParams,2).cv(),Kerror.cv(),lerr.cv())) goto _0;
		c.f.fLine=16;
		if (g->SetMember(ctx,Parm<Obj>(inParams,2).cv(),Kwidth.cv(),lw.cv())) goto _0;
		c.f.fLine=17;
		if (g->SetMember(ctx,Parm<Obj>(inParams,2).cv(),Kheight.cv(),lh.cv())) goto _0;
		{
			Long t15;
			t15=la.get();
			Obj t16;
			c.f.fLine=18;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,42).cv(),t16.cv(),t15.cv(),la.cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Variant t17;
			if (g->GetMember(ctx,t16.cv(),Kencoder.cv(),t17.cv())) goto _0;
			Txt t18;
			if (g->Call(ctx,(PCV[]){t18.cv(),t17.cv()},1,10)) goto _0;
			if (g->SetMember(ctx,Parm<Obj>(inParams,2).cv(),Ktitle.cv(),t18.cv())) goto _0;
		}
		{
			Variant t19;
			c.f.fLine=19;
			if (g->GetMember(ctx,linfo.cv(),Kpreemptive.cv(),t19.cv())) goto _0;
			if (g->SetMember(ctx,Parm<Obj>(inParams,2).cv(),Kpreemptive.cv(),t19.cv())) goto _0;
		}
		{
			Long t20;
			t20=la.get();
			Long t21;
			c.f.fLine=20;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,3).cv(),t21.cv(),t20.cv(),la.cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			if (g->SetMember(ctx,Parm<Obj>(inParams,2).cv(),Kcleanup.cv(),t21.cv())) goto _0;
		}
		{
			Obj t22;
			l__4D__auto__mutex__0=t22.get();
		}
		c.f.fLine=22;
		if (g->Call(ctx,(PCV[]){nullptr,Parm<Obj>(inParams,2).cv(),Ktrigger.cv()},2,1500)) goto _0;
		g->Check(ctx);
_0:
_1:
;
	}

}
