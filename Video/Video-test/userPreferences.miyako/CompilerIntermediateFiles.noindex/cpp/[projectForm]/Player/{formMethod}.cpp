extern Txt K_20page_3D;
extern Txt K_20s_3A_20time_3D;
extern Txt K_20state_3D;
extern Txt K_20time_3D;
extern Txt Kautoplay;
extern Txt Klog;
extern Txt Kmark;
extern Txt Kmovie;
extern Txt Kmuted;
extern Txt Kprofile;
extern Txt Kprofile_20;
extern Txt Kquick;
extern Txt Kround;
extern Txt Ksmall;
extern Txt Kstep;
extern Txt Kstep_20;
extern Txt KtimeEvents;
extern Txt Kunload;
extern Txt Kvideo;
extern Txt Kvolume;
extern Txt kZ5d1rhwbLII;
Asm4d_Proc proc_GUI__STEP;
Asm4d_Proc proc_OUT;
Asm4d_Proc proc_TEST__CHECK;
extern unsigned char D_form_p_Player[];
void form_p_Player( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_form_p_Player);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Long le;
		Long la;
		{
			Long t0;
			c.f.fLine=3;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,388)) goto _0;
			g->Check(ctx);
			if (1!=t0.get()) goto _3;
		}
		{
			Obj t2;
			c.f.fLine=4;
			if (g->Call(ctx,(PCV[]){t2.cv()},0,1466)) goto _0;
			if (g->SetMember(ctx,t2.cv(),Kstep.cv(),Long(0).cv())) goto _0;
		}
		{
			Obj t3;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t3.cv()},0,1466)) goto _0;
			Col t4;
			if (g->Call(ctx,(PCV[]){t4.cv()},0,1472)) goto _0;
			g->Check(ctx);
			if (g->SetMember(ctx,t3.cv(),Klog.cv(),t4.cv())) goto _0;
		}
		{
			Obj t5;
			c.f.fLine=6;
			if (g->Call(ctx,(PCV[]){t5.cv()},0,1466)) goto _0;
			if (g->SetMember(ctx,t5.cv(),KtimeEvents.cv(),Long(0).cv())) goto _0;
		}
		{
			Obj t6;
			c.f.fLine=7;
			if (g->Call(ctx,(PCV[]){t6.cv()},0,1466)) goto _0;
			Long t7;
			if (g->Call(ctx,(PCV[]){t7.cv()},0,459)) goto _0;
			if (g->SetMember(ctx,t6.cv(),Kmark.cv(),t7.cv())) goto _0;
		}
		{
			Obj t8;
			c.f.fLine=8;
			if (g->Call(ctx,(PCV[]){t8.cv()},0,1466)) goto _0;
			Variant t9;
			if (g->Call(ctx,(PCV[]){t9.cv(),Kvideo.cv()},1,1743)) goto _0;
			g->Check(ctx);
			if (g->SetMember(ctx,t8.cv(),Kvideo.cv(),t9.cv())) goto _0;
		}
		{
			Obj t10;
			c.f.fLine=9;
			if (g->Call(ctx,(PCV[]){t10.cv()},0,1466)) goto _0;
			Variant t11;
			if (g->Call(ctx,(PCV[]){t11.cv(),Ksmall.cv()},1,1743)) goto _0;
			g->Check(ctx);
			if (g->SetMember(ctx,t10.cv(),Ksmall.cv(),t11.cv())) goto _0;
		}
		{
			Obj t12;
			c.f.fLine=11;
			if (g->Call(ctx,(PCV[]){t12.cv()},0,1466)) goto _0;
			Variant t13;
			if (g->GetMember(ctx,t12.cv(),Kprofile.cv(),t13.cv())) goto _0;
			Bool t14;
			if (g->OperationOnAny(ctx,7,t13.cv(),Value_null().cv(),t14.cv())) goto _0;
			if (!(t14.get())) goto _5;
		}
		{
			Obj t15;
			c.f.fLine=12;
			if (g->Call(ctx,(PCV[]){t15.cv()},0,1466)) goto _0;
			Variant t16;
			if (g->GetMember(ctx,t15.cv(),Kvideo.cv(),t16.cv())) goto _0;
			Obj t17;
			if (g->Call(ctx,(PCV[]){t17.cv()},0,1466)) goto _0;
			Variant t18;
			if (g->GetMember(ctx,t17.cv(),Kmovie.cv(),t18.cv())) goto _0;
			Bool t19;
			t19=Bool(1).get();
			Obj t20;
			if (g->Call(ctx,(PCV[]){t20.cv(),Kautoplay.cv(),t19.cv(),Kvolume.cv(),Num(0x1.47ae147ae147bp-7).cv()},4,1471)) goto _0;
			g->Check(ctx);
			Txt t21;
			if (!g->GetValue(ctx,(PCV[]){t21.cv(),t18.cv(),nullptr})) goto _0;
			Long t22;
			if (!g->GetValue(ctx,(PCV[]){t22.cv(),t16.cv(),nullptr})) goto _0;
			Long t23;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t23.cv(),t22.cv(),nullptr,(CV*)9,t21.cv(),nullptr,(CV*)33,t20.cv(),nullptr,(CV*)38},3)) goto _0;
			le=t23.get();
		}
		c.f.fLine=13;
		if (g->Call(ctx,(PCV[]){nullptr,Long(300).cv()},1,645)) goto _0;
		g->Check(ctx);
		asm volatile("");
		goto _4;
_5:
		{
			Obj t24;
			c.f.fLine=14;
			if (g->Call(ctx,(PCV[]){t24.cv()},0,1466)) goto _0;
			Variant t25;
			if (g->GetMember(ctx,t24.cv(),Kquick.cv(),t25.cv())) goto _0;
			Bool t26;
			if (!g->GetValue(ctx,(PCV[]){t26.cv(),t25.cv(),nullptr})) goto _0;
			if (!(t26.get())) goto _6;
		}
		{
			Obj t27;
			c.f.fLine=15;
			if (g->Call(ctx,(PCV[]){t27.cv()},0,1466)) goto _0;
			Variant t28;
			if (g->GetMember(ctx,t27.cv(),Kvideo.cv(),t28.cv())) goto _0;
			Obj t29;
			if (g->Call(ctx,(PCV[]){t29.cv()},0,1466)) goto _0;
			Variant t30;
			if (g->GetMember(ctx,t29.cv(),Kmovie.cv(),t30.cv())) goto _0;
			Obj t31;
			if (g->Call(ctx,(PCV[]){t31.cv()},0,1466)) goto _0;
			Variant t32;
			if (g->GetMember(ctx,t31.cv(),Kround.cv(),t32.cv())) goto _0;
			Variant t33;
			if (g->OperationOnAny(ctx,17,t32.cv(),Num(3).cv(),t33.cv())) goto _0;
			Bool t34;
			if (g->OperationOnAny(ctx,5,t33.cv(),Num(0).cv(),t34.cv())) goto _0;
			Bool t35;
			t35=Bool(1).get();
			Bool t36;
			t36=t34.get();
			Obj t37;
			if (g->Call(ctx,(PCV[]){t37.cv(),Kautoplay.cv(),t36.cv(),Kmuted.cv(),t35.cv()},4,1471)) goto _0;
			g->Check(ctx);
			Txt t38;
			if (!g->GetValue(ctx,(PCV[]){t38.cv(),t30.cv(),nullptr})) goto _0;
			Long t39;
			if (!g->GetValue(ctx,(PCV[]){t39.cv(),t28.cv(),nullptr})) goto _0;
			Long t40;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t40.cv(),t39.cv(),nullptr,(CV*)9,t38.cv(),nullptr,(CV*)33,t37.cv(),nullptr,(CV*)38},3)) goto _0;
			le=t40.get();
		}
		{
			Obj t41;
			c.f.fLine=16;
			if (g->Call(ctx,(PCV[]){t41.cv()},0,1466)) goto _0;
			Variant t42;
			if (g->GetMember(ctx,t41.cv(),Kround.cv(),t42.cv())) goto _0;
			Variant t43;
			if (g->OperationOnAny(ctx,17,t42.cv(),Num(4).cv(),t43.cv())) goto _0;
			Variant t44;
			if (g->OperationOnAny(ctx,3,t43.cv(),Num(8).cv(),t44.cv())) goto _0;
			Variant t45;
			if (g->OperationOnAny(ctx,0,Num(1).cv(),t44.cv(),t45.cv())) goto _0;
			if (g->Call(ctx,(PCV[]){nullptr,t45.cv()},1,645)) goto _0;
			g->Check(ctx);
		}
		asm volatile("");
		goto _4;
_6:
		{
			Obj t46;
			c.f.fLine=18;
			if (g->Call(ctx,(PCV[]){t46.cv()},0,1466)) goto _0;
			Variant t47;
			if (g->GetMember(ctx,t46.cv(),Kvideo.cv(),t47.cv())) goto _0;
			Num t48;
			if (g->Call(ctx,(PCV[]){t48.cv(),t47.cv()},1,11)) goto _0;
			Bool t49;
			t49=!GEqual(glob,0,t48.get());
			Obj t50;
			if (g->Call(ctx,(PCV[]){t50.cv()},0,1466)) goto _0;
			Variant t51;
			if (g->GetMember(ctx,t50.cv(),Ksmall.cv(),t51.cv())) goto _0;
			Num t52;
			if (g->Call(ctx,(PCV[]){t52.cv(),t51.cv()},1,11)) goto _0;
			Bool t53;
			t53=!GEqual(glob,0,t52.get());
			Bool t54;
			t54=t49.get()&&t53.get();
			Txt t55;
			t55=kZ5d1rhwbLII.get();
			Bool t56;
			t56=t54.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t56.cv(),t55.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=19;
		if (g->Call(ctx,(PCV[]){nullptr,Long(36).cv()},1,645)) goto _0;
		g->Check(ctx);
_4:
		asm volatile("");
		goto _2;
_3:
		{
			Long t57;
			c.f.fLine=21;
			if (g->Call(ctx,(PCV[]){t57.cv()},0,388)) goto _0;
			g->Check(ctx);
			if (24!=t57.get()) goto _7;
		}
		{
			Txt t59;
			t59=Kunload.get();
			c.f.fLine=22;
			proc_OUT(glob,ctx,1,1,(PCV[]){t59.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_7:
		{
			Long t60;
			c.f.fLine=23;
			if (g->Call(ctx,(PCV[]){t60.cv()},0,388)) goto _0;
			g->Check(ctx);
			if (27!=t60.get()) goto _8;
		}
		{
			Obj t62;
			c.f.fLine=24;
			if (g->Call(ctx,(PCV[]){t62.cv()},0,1466)) goto _0;
			Obj t63;
			if (g->Call(ctx,(PCV[]){t63.cv()},0,1466)) goto _0;
			Variant t64;
			if (g->GetMember(ctx,t63.cv(),Kstep.cv(),t64.cv())) goto _0;
			Variant t65;
			if (g->OperationOnAny(ctx,0,t64.cv(),Num(1).cv(),t65.cv())) goto _0;
			if (g->SetMember(ctx,t62.cv(),Kstep.cv(),t65.cv())) goto _0;
		}
		{
			Obj t66;
			c.f.fLine=25;
			if (g->Call(ctx,(PCV[]){t66.cv()},0,1466)) goto _0;
			Variant t67;
			if (g->GetMember(ctx,t66.cv(),Kvideo.cv(),t67.cv())) goto _0;
			Long t68;
			if (!g->GetValue(ctx,(PCV[]){t68.cv(),t67.cv(),nullptr})) goto _0;
			la=t68.get();
		}
		{
			Obj t69;
			c.f.fLine=27;
			if (g->Call(ctx,(PCV[]){t69.cv()},0,1466)) goto _0;
			Variant t70;
			if (g->GetMember(ctx,t69.cv(),Kprofile.cv(),t70.cv())) goto _0;
			Bool t71;
			if (g->OperationOnAny(ctx,7,t70.cv(),Value_null().cv(),t71.cv())) goto _0;
			if (!(t71.get())) goto _10;
		}
		{
			Obj t72;
			c.f.fLine=28;
			if (g->Call(ctx,(PCV[]){t72.cv()},0,1466)) goto _0;
			Variant t73;
			if (g->GetMember(ctx,t72.cv(),Kstep.cv(),t73.cv())) goto _0;
			Variant t74;
			if (g->OperationOnAny(ctx,3,t73.cv(),Num(5).cv(),t74.cv())) goto _0;
			Txt t75;
			if (g->Call(ctx,(PCV[]){t75.cv(),t74.cv()},1,10)) goto _0;
			Txt t76;
			g->AddString(Kprofile_20.get(),t75.get(),t76.get());
			Txt t77;
			g->AddString(t76.get(),K_20s_3A_20time_3D.get(),t77.get());
			Long t78;
			t78=la.get();
			Num t79;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,15).cv(),t79.cv(),t78.cv(),la.cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Txt t80;
			if (g->Call(ctx,(PCV[]){t80.cv(),t79.cv()},1,10)) goto _0;
			Txt t81;
			g->AddString(t77.get(),t80.get(),t81.get());
			Txt t82;
			g->AddString(t81.get(),K_20state_3D.get(),t82.get());
			Long t83;
			t83=la.get();
			Long t84;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t84.cv(),t83.cv(),la.cv(),(CV*)9},1)) goto _0;
			Txt t85;
			if (g->Call(ctx,(PCV[]){t85.cv(),t84.cv()},1,10)) goto _0;
			Txt t86;
			g->AddString(t82.get(),t85.get(),t86.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t86.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t87;
			c.f.fLine=29;
			if (g->Call(ctx,(PCV[]){t87.cv()},0,1466)) goto _0;
			Variant t88;
			if (g->GetMember(ctx,t87.cv(),Kstep.cv(),t88.cv())) goto _0;
			Bool t89;
			if (g->OperationOnAny(ctx,6,t88.cv(),Num(5).cv(),t89.cv())) goto _0;
			if (!(t89.get())) goto _11;
		}
		{
			Long t90;
			t90=la.get();
			Long t91;
			c.f.fLine=30;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,12).cv(),t91.cv(),t90.cv(),la.cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			le=t91.get();
		}
_11:
		{
			Obj t92;
			c.f.fLine=32;
			if (g->Call(ctx,(PCV[]){t92.cv()},0,1466)) goto _0;
			Variant t93;
			if (g->GetMember(ctx,t92.cv(),Kstep.cv(),t93.cv())) goto _0;
			Bool t94;
			if (g->OperationOnAny(ctx,6,t93.cv(),Num(7).cv(),t94.cv())) goto _0;
			if (!(t94.get())) goto _12;
		}
		c.f.fLine=33;
		if (g->Call(ctx,(PCV[]){nullptr},0,270)) goto _0;
		g->Check(ctx);
_12:
		asm volatile("");
		goto _9;
_10:
		{
			Obj t95;
			c.f.fLine=35;
			if (g->Call(ctx,(PCV[]){t95.cv()},0,1466)) goto _0;
			Variant t96;
			if (g->GetMember(ctx,t95.cv(),Kquick.cv(),t96.cv())) goto _0;
			Bool t97;
			if (!g->GetValue(ctx,(PCV[]){t97.cv(),t96.cv(),nullptr})) goto _0;
			if (!(t97.get())) goto _13;
		}
		c.f.fLine=36;
		if (g->Call(ctx,(PCV[]){nullptr},0,270)) goto _0;
		g->Check(ctx);
		asm volatile("");
		goto _9;
_13:
		{
			Obj t98;
			c.f.fLine=38;
			if (g->Call(ctx,(PCV[]){t98.cv()},0,1466)) goto _0;
			Variant t99;
			if (g->GetMember(ctx,t98.cv(),Kstep.cv(),t99.cv())) goto _0;
			Txt t100;
			if (g->Call(ctx,(PCV[]){t100.cv(),t99.cv()},1,10)) goto _0;
			Txt t101;
			g->AddString(Kstep_20.get(),t100.get(),t101.get());
			Txt t102;
			g->AddString(t101.get(),K_20page_3D.get(),t102.get());
			Long t103;
			if (g->Call(ctx,(PCV[]){t103.cv()},0,276)) goto _0;
			g->Check(ctx);
			Txt t104;
			if (g->Call(ctx,(PCV[]){t104.cv(),t103.cv()},1,10)) goto _0;
			Txt t105;
			g->AddString(t102.get(),t104.get(),t105.get());
			Txt t106;
			g->AddString(t105.get(),K_20state_3D.get(),t106.get());
			Long t107;
			t107=la.get();
			Long t108;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t108.cv(),t107.cv(),la.cv(),(CV*)9},1)) goto _0;
			Txt t109;
			if (g->Call(ctx,(PCV[]){t109.cv(),t108.cv()},1,10)) goto _0;
			Txt t110;
			g->AddString(t106.get(),t109.get(),t110.get());
			Txt t111;
			g->AddString(t110.get(),K_20time_3D.get(),t111.get());
			Long t112;
			t112=la.get();
			Num t113;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,15).cv(),t113.cv(),t112.cv(),la.cv(),(CV*)9},1)) goto _0;
			Txt t114;
			if (g->Call(ctx,(PCV[]){t114.cv(),t113.cv()},1,10)) goto _0;
			Txt t115;
			g->AddString(t111.get(),t114.get(),t115.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t115.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t116;
			t116=la.get();
			c.f.fLine=39;
			proc_GUI__STEP(glob,ctx,1,1,(PCV[]){t116.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_9:
		asm volatile("");
		goto _2;
_8:
_2:
_0:
_1:
;
	}

}
