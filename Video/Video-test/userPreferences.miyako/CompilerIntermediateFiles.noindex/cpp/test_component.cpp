extern Txt KVideo;
extern Txt KVideoPlayer;
extern Txt Kbad_20source;
extern Txt Kborrowed;
extern Txt Kcapture;
extern Txt Kcode;
extern Txt Kcurrent_20frame;
extern Txt Kdispose;
extern Txt Kdispose_20again;
extern Txt Kduration;
extern Txt Kerror_20detail;
extern Txt KlastError;
extern Txt Kload;
extern Txt Knew;
extern Txt Knope;
extern Txt Knumbered_2Emp4;
extern Txt Kone_20step;
extern Txt Kowned;
extern Txt Kowned_20token;
extern Txt Kplay;
extern Txt Kready;
extern Txt Kseek;
extern Txt Kstate;
extern Txt KstepFrame;
extern Txt Kstep_20back;
extern Txt Ktime;
extern Txt Ktime_20back;
extern Txt Ktimed_20frame;
extern Txt Ktimeout;
extern Txt Ktoken;
extern Txt k930vrRiFxfg;
extern Txt kHHA_vBOUZS8;
extern Txt kchxdLA1RDy8;
extern Txt kwRGIJHnlr_I;
Asm4d_Proc proc_TEST__CHECK;
Asm4d_Proc proc_TEST__MEDIA;
extern unsigned char D_proc_TEST__COMPONENT[];
void proc_TEST__COMPONENT( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_TEST__COMPONENT);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Long ltoken;
		Long ly;
		Long lx;
		Pic lp;
		Obj lw;
		Obj lv;
		{
			Obj t0;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,1710)) goto _0;
			Variant t1;
			if (g->Call(ctx,(PCV[]){t1.cv(),t0.cv(),KVideo.cv(),Long(56).cv()},3,1496)) goto _0;
			g->Check(ctx);
			Variant t2;
			if (g->Call(ctx,(PCV[]){t2.cv(),t1.cv(),KVideoPlayer.cv(),Long(56).cv()},3,1496)) goto _0;
			Variant t3;
			if (g->Call(ctx,(PCV[]){t3.cv(),t2.cv(),Knew.cv()},2,1498)) goto _0;
			Obj t4;
			if (!g->GetValue(ctx,(PCV[]){t4.cv(),t3.cv(),nullptr})) goto _0;
			lv=t4.get();
		}
		{
			Variant t5;
			c.f.fLine=6;
			if (g->Call(ctx,(PCV[]){t5.cv(),lv.cv(),Ktoken.cv(),Long(4).cv()},3,1496)) goto _0;
			g->Check(ctx);
			Bool t6;
			if (g->OperationOnAny(ctx,5,t5.cv(),Num(0).cv(),t6.cv())) goto _0;
			Variant t7;
			if (g->Call(ctx,(PCV[]){t7.cv(),lv.cv(),Kowned.cv(),Long(10).cv()},3,1496)) goto _0;
			Variant t8;
			if (g->OperationOnAny(ctx,8,t6.cv(),t7.cv(),t8.cv())) goto _0;
			Txt t9;
			t9=Kowned_20token.get();
			Bool t10;
			if (!g->GetValue(ctx,(PCV[]){t10.cv(),t8.cv(),nullptr})) goto _0;
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t10.cv(),t9.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Txt t11;
			t11=Knumbered_2Emp4.get();
			Txt t12;
			c.f.fLine=7;
			proc_TEST__MEDIA(glob,ctx,1,1,(PCV[]){t11.cv()},t12.cv());
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
			Obj t13;
			if (g->Call(ctx,(PCV[]){t13.cv(),Ktimeout.cv(),Long(10).cv()},2,1471)) goto _0;
			g->Check(ctx);
			Variant t14;
			if (g->Call(ctx,(PCV[]){t14.cv(),lv.cv(),Kload.cv(),t12.cv(),t13.cv()},4,1498)) goto _0;
			Bool t15;
			if (g->OperationOnAny(ctx,6,t14.cv(),Num(0).cv(),t15.cv())) goto _0;
			Txt t16;
			t16=Kload.get();
			Bool t17;
			t17=t15.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t17.cv(),t16.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t18;
			c.f.fLine=8;
			if (g->Call(ctx,(PCV[]){t18.cv(),lv.cv(),Kstate.cv(),Long(19).cv()},3,1496)) goto _0;
			g->Check(ctx);
			Bool t19;
			if (g->OperationOnAny(ctx,6,t18.cv(),Long(2).cv(),t19.cv())) goto _0;
			Variant t20;
			if (g->GetMember(ctx,lv.cv(),Kduration.cv(),t20.cv())) goto _0;
			Variant t21;
			if (g->OperationOnAny(ctx,1,t20.cv(),Num(10).cv(),t21.cv())) goto _0;
			Num t22;
			if (g->Call(ctx,(PCV[]){t22.cv(),t21.cv()},1,99)) goto _0;
			Bool t23;
			t23=!GEqual(glob,t22.get(),0x1.47ae147ae147bp-7);
			Bool t24;
			t24=t19.get()&&t23.get();
			Txt t25;
			t25=Kready.get();
			Bool t26;
			t26=t24.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t26.cv(),t25.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t27;
			c.f.fLine=9;
			if (g->Call(ctx,(PCV[]){t27.cv(),lv.cv(),Kseek.cv(),Long(2).cv()},3,1498)) goto _0;
			g->Check(ctx);
			Bool t28;
			if (g->OperationOnAny(ctx,6,t27.cv(),Num(0).cv(),t28.cv())) goto _0;
			Txt t29;
			t29=Kseek.get();
			Bool t30;
			t30=t28.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t30.cv(),t29.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t31;
			c.f.fLine=10;
			if (g->Call(ctx,(PCV[]){t31.cv(),lv.cv(),KstepFrame.cv()},2,1498)) goto _0;
			g->Check(ctx);
			Bool t32;
			if (g->OperationOnAny(ctx,6,t31.cv(),Num(0).cv(),t32.cv())) goto _0;
			Txt t33;
			t33=Kone_20step.get();
			Bool t34;
			t34=t32.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t34.cv(),t33.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t35;
			c.f.fLine=11;
			if (g->GetMember(ctx,lv.cv(),Ktime.cv(),t35.cv())) goto _0;
			Variant t36;
			if (g->OperationOnAny(ctx,1,t35.cv(),Num(0x1.0444444444444p+1).cv(),t36.cv())) goto _0;
			Num t37;
			if (g->Call(ctx,(PCV[]){t37.cv(),t36.cv()},1,99)) goto _0;
			Bool t38;
			t38=!GEqual(glob,t37.get(),0x1.a36e2eb1c432dp-14);
			Txt t39;
			t39=Ktime.get();
			Bool t40;
			t40=t38.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t40.cv(),t39.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t41;
			c.f.fLine=12;
			if (g->Call(ctx,(PCV[]){t41.cv(),lv.cv(),KstepFrame.cv(),Long(-1).cv()},3,1498)) goto _0;
			g->Check(ctx);
			Bool t42;
			if (g->OperationOnAny(ctx,6,t41.cv(),Num(0).cv(),t42.cv())) goto _0;
			Txt t43;
			t43=Kstep_20back.get();
			Bool t44;
			t44=t42.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t44.cv(),t43.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t45;
			c.f.fLine=13;
			if (g->GetMember(ctx,lv.cv(),Ktime.cv(),t45.cv())) goto _0;
			Variant t46;
			if (g->OperationOnAny(ctx,1,t45.cv(),Num(2).cv(),t46.cv())) goto _0;
			Num t47;
			if (g->Call(ctx,(PCV[]){t47.cv(),t46.cv()},1,99)) goto _0;
			Bool t48;
			t48=!GEqual(glob,t47.get(),0x1.a36e2eb1c432dp-14);
			Txt t49;
			t49=Ktime_20back.get();
			Bool t50;
			t50=t48.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t50.cv(),t49.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t51;
			c.f.fLine=14;
			if (g->Call(ctx,(PCV[]){t51.cv(),lv.cv(),Kcapture.cv()},2,1498)) goto _0;
			g->Check(ctx);
			Pic t52;
			if (!g->GetValue(ctx,(PCV[]){t52.cv(),t51.cv(),nullptr})) goto _0;
			lp=t52.get();
		}
		{
			Ref t53;
			t53.setLocalRef(ctx,ly.cv());
			Ref t54;
			t54.setLocalRef(ctx,lx.cv());
			c.f.fLine=15;
			if (g->Call(ctx,(PCV[]){nullptr,lp.cv(),t54.cv(),t53.cv()},3,457)) goto _0;
			g->Check(ctx);
		}
		{
			Bool t55;
			t55=640==lx.get();
			Bool t56;
			t56=360==ly.get();
			Bool t57;
			t57=t55.get()&&t56.get();
			Txt t58;
			t58=Kcurrent_20frame.get();
			Bool t59;
			t59=t57.get();
			c.f.fLine=16;
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t59.cv(),t58.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t60;
			c.f.fLine=17;
			if (g->Call(ctx,(PCV[]){t60.cv(),lv.cv(),Kcapture.cv(),Num(0x1.028f5c28f5c29p+0).cv(),Long(320).cv(),Long(180).cv()},5,1498)) goto _0;
			g->Check(ctx);
			Pic t61;
			if (!g->GetValue(ctx,(PCV[]){t61.cv(),t60.cv(),nullptr})) goto _0;
			lp=t61.get();
		}
		{
			Ref t62;
			t62.setLocalRef(ctx,ly.cv());
			Ref t63;
			t63.setLocalRef(ctx,lx.cv());
			c.f.fLine=18;
			if (g->Call(ctx,(PCV[]){nullptr,lp.cv(),t63.cv(),t62.cv()},3,457)) goto _0;
			g->Check(ctx);
		}
		{
			Bool t64;
			t64=320==lx.get();
			Bool t65;
			t65=180==ly.get();
			Bool t66;
			t66=t64.get()&&t65.get();
			Txt t67;
			t67=Ktimed_20frame.get();
			Bool t68;
			t68=t66.get();
			c.f.fLine=19;
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t68.cv(),t67.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t69;
			c.f.fLine=20;
			if (g->Call(ctx,(PCV[]){t69.cv(),lv.cv(),Kplay.cv()},2,1498)) goto _0;
			g->Check(ctx);
			Bool t70;
			if (g->OperationOnAny(ctx,6,t69.cv(),Long(11).cv(),t70.cv())) goto _0;
			Txt t71;
			t71=kwRGIJHnlr_I.get();
			Bool t72;
			t72=t70.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t72.cv(),t71.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t73;
			c.f.fLine=21;
			if (g->Call(ctx,(PCV[]){t73.cv(),lv.cv(),Kload.cv(),Knope.cv()},3,1498)) goto _0;
			g->Check(ctx);
			Bool t74;
			if (g->OperationOnAny(ctx,6,t73.cv(),Long(2).cv(),t74.cv())) goto _0;
			Txt t75;
			t75=Kbad_20source.get();
			Bool t76;
			t76=t74.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t76.cv(),t75.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t77;
			c.f.fLine=22;
			if (g->Call(ctx,(PCV[]){t77.cv(),lv.cv(),KlastError.cv(),Long(19).cv()},3,1496)) goto _0;
			g->Check(ctx);
			Variant t78;
			if (g->GetMember(ctx,t77.cv(),Kcode.cv(),t78.cv())) goto _0;
			Bool t79;
			if (g->OperationOnAny(ctx,6,t78.cv(),Long(2).cv(),t79.cv())) goto _0;
			Txt t80;
			t80=Kerror_20detail.get();
			Bool t81;
			t81=t79.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t81.cv(),t80.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t82;
			c.f.fLine=23;
			if (g->Call(ctx,(PCV[]){t82.cv(),lv.cv(),Ktoken.cv(),Long(4).cv()},3,1496)) goto _0;
			g->Check(ctx);
			Long t83;
			if (!g->GetValue(ctx,(PCV[]){t83.cv(),t82.cv(),nullptr})) goto _0;
			ltoken=t83.get();
		}
		{
			Obj t84;
			c.f.fLine=24;
			if (g->Call(ctx,(PCV[]){t84.cv()},0,1710)) goto _0;
			Variant t85;
			if (g->Call(ctx,(PCV[]){t85.cv(),t84.cv(),KVideo.cv(),Long(56).cv()},3,1496)) goto _0;
			g->Check(ctx);
			Variant t86;
			if (g->Call(ctx,(PCV[]){t86.cv(),t85.cv(),KVideoPlayer.cv(),Long(56).cv()},3,1496)) goto _0;
			Variant t87;
			if (g->Call(ctx,(PCV[]){t87.cv(),t86.cv(),Knew.cv(),ltoken.cv()},3,1498)) goto _0;
			Obj t88;
			if (!g->GetValue(ctx,(PCV[]){t88.cv(),t87.cv(),nullptr})) goto _0;
			lw=t88.get();
		}
		{
			Variant t89;
			c.f.fLine=25;
			if (g->GetMember(ctx,lw.cv(),Kowned.cv(),t89.cv())) goto _0;
			Bool t90;
			if (!g->GetValue(ctx,(PCV[]){t90.cv(),t89.cv(),nullptr})) goto _0;
			Bool t91;
			t91=!(t90.get());
			Txt t92;
			t92=Kborrowed.get();
			Bool t93;
			t93=t91.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t93.cv(),t92.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t94;
			c.f.fLine=26;
			if (g->Call(ctx,(PCV[]){t94.cv(),lw.cv(),Kdispose.cv()},2,1498)) goto _0;
			g->Check(ctx);
			Bool t95;
			if (g->OperationOnAny(ctx,6,t94.cv(),Num(0).cv(),t95.cv())) goto _0;
			Txt t96;
			t96=kchxdLA1RDy8.get();
			Bool t97;
			t97=t95.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t97.cv(),t96.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t98;
			t98=ltoken.get();
			Long t99;
			c.f.fLine=27;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t99.cv(),t98.cv(),ltoken.cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t100;
			t100=0<=t99.get();
			Txt t101;
			t101=kHHA_vBOUZS8.get();
			Bool t102;
			t102=t100.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t102.cv(),t101.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t103;
			c.f.fLine=28;
			if (g->Call(ctx,(PCV[]){t103.cv(),lv.cv(),Kdispose.cv()},2,1498)) goto _0;
			g->Check(ctx);
			Bool t104;
			if (g->OperationOnAny(ctx,6,t103.cv(),Num(0).cv(),t104.cv())) goto _0;
			Txt t105;
			t105=Kdispose.get();
			Bool t106;
			t106=t104.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t106.cv(),t105.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Variant t107;
			c.f.fLine=29;
			if (g->Call(ctx,(PCV[]){t107.cv(),lv.cv(),Kdispose.cv()},2,1498)) goto _0;
			g->Check(ctx);
			Bool t108;
			if (g->OperationOnAny(ctx,6,t107.cv(),Num(0).cv(),t108.cv())) goto _0;
			Txt t109;
			t109=Kdispose_20again.get();
			Bool t110;
			t110=t108.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t110.cv(),t109.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t111;
			t111=ltoken.get();
			Long t112;
			c.f.fLine=30;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t112.cv(),t111.cv(),ltoken.cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t113;
			t113=-1==t112.get();
			Txt t114;
			t114=k930vrRiFxfg.get();
			Bool t115;
			t115=t113.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t115.cv(),t114.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_0:
_1:
;
	}

}
