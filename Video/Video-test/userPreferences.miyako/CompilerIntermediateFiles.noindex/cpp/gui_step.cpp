extern Txt K01_2Dempty;
extern Txt K02_2Dready;
extern Txt K03_2Dplaying;
extern Txt K04_2Dframe30;
extern Txt K05_2Dfill;
extern Txt K06_2Dactual;
extern Txt K08_2Dpage2;
extern Txt K09_2Dpage1;
extern Txt K10_2Dhidden;
extern Txt K11_2Dfullscreen;
extern Txt K13_2Derror_2Dmoved;
extern Txt K_20;
extern Txt K_20_20;
extern Txt K_20_20focus_3D;
extern Txt Kaccepted;
extern Txt Kautoplay;
extern Txt KcloseOnEnd;
extern Txt Kcode;
extern Txt KcountValues;
extern Txt Kcurrent_20picture;
extern Txt Kdesign_20volume;
extern Txt Kdir;
extern Txt Kerror;
extern Txt Kerror_20code;
extern Txt Kevent_20method;
extern Txt Kexact_20seek;
extern Txt Kfullscreen;
extern Txt Kgui__event;
extern Txt Kgui__inner;
extern Txt Kh264_2Emkv;
extern Txt Khevc__hlg_2Emov;
extern Txt KindexOf;
extern Txt Kjoin;
extern Txt Kleft_20fullscreen;
extern Txt Kloading;
extern Txt Klog;
extern Txt Kloop;
extern Txt Kmark;
extern Txt Kmovie;
extern Txt Kmuted;
extern Txt Kopen;
extern Txt Kpause;
extern Txt Kplay;
extern Txt Kplaying;
extern Txt Kready;
extern Txt Kready_20first;
extern Txt Kreopen;
extern Txt Krotated_2Emov;
extern Txt Ksecond;
extern Txt Kseek_20time;
extern Txt Ksequence_20;
extern Txt Ksmall;
extern Txt KstartTime;
extern Txt Kstep;
extern Txt Ksub;
extern Txt Ksubscribe;
extern Txt KtimeEvents;
extern Txt Ktime_20events_20;
extern Txt Kvideo;
extern Txt Kwait;
extern Txt Kx;
extern Txt k$dFzy53E_sM;
extern Txt k43s9652xjec;
extern Txt kAuXPvsRGrpQ;
extern Txt kHHEyIEPfRac;
extern Txt kLX01phJVt9w;
extern Txt kPKDJ6WfQGLY;
extern Txt kQaHcx8VrdCY;
extern Txt kR$y5VUEjT0c;
extern Txt kTq5IIYVDtVM;
extern Txt kVO0r1VlpRYM;
extern Txt kX$QACFAMBpA;
extern Txt kaKP5LA7xc1Q;
extern Txt kguMGTGoehj4;
extern Txt khiDrkR2pzLs;
extern Txt kkGdO729cgdA;
extern Txt kmqKr$OrUHMc;
extern Txt ko9yAWdaCIHA;
extern Txt kqWSvkBORew4;
extern Txt kxcFrHWGBXOo;
extern Txt kyq2hioahRjU;
Asm4d_Proc proc_GUI__CAPTURE;
Asm4d_Proc proc_OUT;
Asm4d_Proc proc_TEST__CHECK;
Asm4d_Proc proc_TEST__MEDIA;
extern unsigned char D_proc_GUI__STEP[];
void proc_GUI__STEP( Asm4d_globals *glob, tProcessGlobals *ctx, int32_t inNbExplicitParam, int32_t inNbParam, PCV inParams[], CV *outResult)
{
	CallChain c(ctx,D_proc_GUI__STEP);
	if (!ctx->doingAbort && c.f.fLine==0) {
		Long li;
		Long linner;
		Long lw;
		Long v0;
		Long v1;
		Long lh;
		Pic lp;
		{
			Obj t0;
			c.f.fLine=5;
			if (g->Call(ctx,(PCV[]){t0.cv()},0,1466)) goto _0;
			Variant t1;
			if (g->GetMember(ctx,t0.cv(),Kstep.cv(),t1.cv())) goto _0;
			Bool t2;
			if (g->OperationOnAny(ctx,6,t1.cv(),Num(1).cv(),t2.cv())) goto _0;
			if (!(t2.get())) goto _3;
		}
		c.f.fLine=6;
		{
			Long t3;
			t3=Parm<Long>(inParams,1).get();
			Num t4;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,27).cv(),t4.cv(),t3.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t5;
			t5=Equal(glob,0x1p-1,t4.get());
			Txt t6;
			t6=Kdesign_20volume.get();
			Bool t7;
			t7=t5.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t7.cv(),t6.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t8;
			c.f.fLine=7;
			if (g->Call(ctx,(PCV[]){t8.cv()},0,1466)) goto _0;
			Variant t9;
			if (g->GetMember(ctx,t8.cv(),Ksmall.cv(),t9.cv())) goto _0;
			Long t10;
			if (!g->GetValue(ctx,(PCV[]){t10.cv(),t9.cv(),nullptr})) goto _0;
			Long t11;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,31).cv(),t11.cv(),t10.cv(),nullptr,(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t12;
			t12=2==t11.get();
			Obj t13;
			if (g->Call(ctx,(PCV[]){t13.cv()},0,1466)) goto _0;
			Variant t14;
			if (g->GetMember(ctx,t13.cv(),Ksmall.cv(),t14.cv())) goto _0;
			Long t15;
			if (!g->GetValue(ctx,(PCV[]){t15.cv(),t14.cv(),nullptr})) goto _0;
			Long t16;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,29).cv(),t16.cv(),t15.cv(),nullptr,(CV*)9},1)) goto _0;
			Bool t17;
			t17=1==t16.get();
			Bool t18;
			t18=t12.get()&&t17.get();
			Txt t19;
			t19=kxcFrHWGBXOo.get();
			Bool t20;
			t20=t18.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t20.cv(),t19.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t21;
			t21=0;
			Txt t22;
			t22=K01_2Dempty.get();
			c.f.fLine=8;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t22.cv(),t21.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Num t23;
			t23=0x1p-2;
			Txt t24;
			t24=Kgui__event.get();
			c.f.fLine=9;
			Long t25;
			t25=Parm<Long>(inParams,1).get();
			Long t26;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,48).cv(),t26.cv(),t25.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t24.cv(),nullptr,(CV*)33,t23.cv(),nullptr,(CV*)65537},3)) goto _0;
			g->Check(ctx);
			Bool t27;
			t27=0==t26.get();
			Txt t28;
			t28=Ksubscribe.get();
			Bool t29;
			t29=t27.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t29.cv(),t28.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=10;
		{
			Long t30;
			t30=Parm<Long>(inParams,1).get();
			Txt t31;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,49).cv(),t31.cv(),t30.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t32;
			t32=g->CompareString(ctx,t31.get(),Kgui__event.get())==0;
			Txt t33;
			t33=Kevent_20method.get();
			Bool t34;
			t34=t32.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t34.cv(),t33.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t35;
			c.f.fLine=11;
			if (g->Call(ctx,(PCV[]){t35.cv()},0,1466)) goto _0;
			Variant t36;
			if (g->GetMember(ctx,t35.cv(),Kmovie.cv(),t36.cv())) goto _0;
			Bool t37;
			t37=Bool(1).get();
			Obj t38;
			if (g->Call(ctx,(PCV[]){t38.cv(),Kwait.cv(),t37.cv()},2,1471)) goto _0;
			g->Check(ctx);
			Txt t39;
			if (!g->GetValue(ctx,(PCV[]){t39.cv(),t36.cv(),nullptr})) goto _0;
			Long t40;
			t40=Parm<Long>(inParams,1).get();
			Long t41;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t41.cv(),t40.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t39.cv(),nullptr,(CV*)33,t38.cv(),nullptr,(CV*)38},3)) goto _0;
			Bool t42;
			t42=11==t41.get();
			Txt t43;
			t43=k43s9652xjec.get();
			Bool t44;
			t44=t42.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t44.cv(),t43.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t45;
			c.f.fLine=12;
			if (g->Call(ctx,(PCV[]){t45.cv()},0,1466)) goto _0;
			Long t46;
			if (g->Call(ctx,(PCV[]){t46.cv()},0,459)) goto _0;
			if (g->SetMember(ctx,t45.cv(),Kmark.cv(),t46.cv())) goto _0;
		}
		{
			Obj t47;
			c.f.fLine=13;
			if (g->Call(ctx,(PCV[]){t47.cv()},0,1466)) goto _0;
			Variant t48;
			if (g->GetMember(ctx,t47.cv(),Kmovie.cv(),t48.cv())) goto _0;
			Bool t49;
			t49=Bool(1).get();
			Obj t50;
			if (g->Call(ctx,(PCV[]){t50.cv(),Kmuted.cv(),t49.cv()},2,1471)) goto _0;
			g->Check(ctx);
			Txt t51;
			if (!g->GetValue(ctx,(PCV[]){t51.cv(),t48.cv(),nullptr})) goto _0;
			Long t52;
			t52=Parm<Long>(inParams,1).get();
			Long t53;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t53.cv(),t52.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t51.cv(),nullptr,(CV*)33,t50.cv(),nullptr,(CV*)38},3)) goto _0;
			Bool t54;
			t54=0==t53.get();
			Txt t55;
			t55=Kaccepted.get();
			Bool t56;
			t56=t54.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t56.cv(),t55.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=14;
		{
			Long t57;
			t57=Parm<Long>(inParams,1).get();
			Long t58;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t58.cv(),t57.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t59;
			t59=1==t58.get();
			Txt t60;
			t60=Kloading.get();
			Bool t61;
			t61=t59.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t61.cv(),t60.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t62;
			c.f.fLine=15;
			if (g->Call(ctx,(PCV[]){t62.cv()},0,1466)) goto _0;
			Variant t63;
			if (g->GetMember(ctx,t62.cv(),Ksmall.cv(),t63.cv())) goto _0;
			Txt t64;
			t64=Krotated_2Emov.get();
			Txt t65;
			proc_TEST__MEDIA(glob,ctx,1,1,(PCV[]){t64.cv()},t65.cv());
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
			Bool t66;
			t66=Bool(1).get();
			Bool t67;
			t67=Bool(1).get();
			Obj t68;
			if (g->Call(ctx,(PCV[]){t68.cv(),Kautoplay.cv(),t67.cv(),Kloop.cv(),t66.cv()},4,1471)) goto _0;
			g->Check(ctx);
			Long t69;
			if (!g->GetValue(ctx,(PCV[]){t69.cv(),t63.cv(),nullptr})) goto _0;
			Long t70;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t70.cv(),t69.cv(),nullptr,(CV*)9,t65.cv(),nullptr,(CV*)33,t68.cv(),nullptr,(CV*)38},3)) goto _0;
			Bool t71;
			t71=0==t70.get();
			Txt t72;
			t72=Ksmall.get();
			Bool t73;
			t73=t71.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t73.cv(),t72.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Ref t74;
			t74.setLocalRef(ctx,linner.cv());
			c.f.fLine=16;
			if (g->Call(ctx,(PCV[]){nullptr,Ksub.cv(),Kgui__inner.cv(),t74.cv(),Kopen.cv()},4,1085)) goto _0;
			g->Check(ctx);
		}
		asm volatile("");
		goto _2;
_3:
		{
			Obj t75;
			c.f.fLine=17;
			if (g->Call(ctx,(PCV[]){t75.cv()},0,1466)) goto _0;
			Variant t76;
			if (g->GetMember(ctx,t75.cv(),Kstep.cv(),t76.cv())) goto _0;
			Bool t77;
			if (g->OperationOnAny(ctx,6,t76.cv(),Num(2).cv(),t77.cv())) goto _0;
			if (!(t77.get())) goto _4;
		}
		{
			Obj t78;
			c.f.fLine=18;
			if (g->Call(ctx,(PCV[]){t78.cv()},0,1466)) goto _0;
			Variant t79;
			if (g->GetMember(ctx,t78.cv(),Klog.cv(),t79.cv())) goto _0;
			Variant t80;
			if (g->Call(ctx,(PCV[]){t80.cv(),t79.cv(),KindexOf.cv(),Kready.cv()},3,1498)) goto _0;
			g->Check(ctx);
			Bool t81;
			if (g->OperationOnAny(ctx,6,t80.cv(),Num(0).cv(),t81.cv())) goto _0;
			Txt t82;
			t82=Kready_20first.get();
			Bool t83;
			t83=t81.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t83.cv(),t82.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t84;
			t84=0;
			Txt t85;
			t85=K02_2Dready.get();
			c.f.fLine=19;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t85.cv(),t84.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t86;
			c.f.fLine=20;
			if (g->Call(ctx,(PCV[]){t86.cv()},0,1466)) goto _0;
			Long t87;
			if (g->Call(ctx,(PCV[]){t87.cv()},0,459)) goto _0;
			if (g->SetMember(ctx,t86.cv(),Kmark.cv(),t87.cv())) goto _0;
		}
		{
			Num t88;
			t88=0;
			c.f.fLine=21;
			Long t89;
			t89=Parm<Long>(inParams,1).get();
			Long t90;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,11).cv(),t90.cv(),t89.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t88.cv(),nullptr,(CV*)65537},2)) goto _0;
			g->Check(ctx);
			Bool t91;
			t91=0==t90.get();
			Txt t92;
			t92=Kplay.get();
			Bool t93;
			t93=t91.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t93.cv(),t92.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_4:
		{
			Obj t94;
			c.f.fLine=22;
			if (g->Call(ctx,(PCV[]){t94.cv()},0,1466)) goto _0;
			Variant t95;
			if (g->GetMember(ctx,t94.cv(),Kstep.cv(),t95.cv())) goto _0;
			Bool t96;
			if (g->OperationOnAny(ctx,6,t95.cv(),Num(4).cv(),t96.cv())) goto _0;
			if (!(t96.get())) goto _5;
		}
		c.f.fLine=23;
		{
			Long t97;
			t97=Parm<Long>(inParams,1).get();
			Long t98;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t98.cv(),t97.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t99;
			t99=3==t98.get();
			Txt t100;
			t100=Kplaying.get();
			Bool t101;
			t101=t99.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t101.cv(),t100.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t102;
			c.f.fLine=24;
			if (g->Call(ctx,(PCV[]){t102.cv()},0,1466)) goto _0;
			Variant t103;
			if (g->GetMember(ctx,t102.cv(),Ksmall.cv(),t103.cv())) goto _0;
			Long t104;
			if (!g->GetValue(ctx,(PCV[]){t104.cv(),t103.cv(),nullptr})) goto _0;
			Long t105;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t105.cv(),t104.cv(),nullptr,(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t106;
			t106=3==t105.get();
			Txt t107;
			t107=kmqKr$OrUHMc.get();
			Bool t108;
			t108=t106.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t108.cv(),t107.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t109;
			c.f.fLine=25;
			if (g->Call(ctx,(PCV[]){t109.cv()},0,1466)) goto _0;
			Variant t110;
			if (g->GetMember(ctx,t109.cv(),KtimeEvents.cv(),t110.cv())) goto _0;
			Bool t111;
			if (g->OperationOnAny(ctx,12,t110.cv(),Num(2).cv(),t111.cv())) goto _0;
			Obj t112;
			if (g->Call(ctx,(PCV[]){t112.cv()},0,1466)) goto _0;
			Variant t113;
			if (g->GetMember(ctx,t112.cv(),KtimeEvents.cv(),t113.cv())) goto _0;
			Bool t114;
			if (g->OperationOnAny(ctx,11,t113.cv(),Num(6).cv(),t114.cv())) goto _0;
			Bool t115;
			t115=t111.get()&&t114.get();
			Obj t116;
			if (g->Call(ctx,(PCV[]){t116.cv()},0,1466)) goto _0;
			Variant t117;
			if (g->GetMember(ctx,t116.cv(),KtimeEvents.cv(),t117.cv())) goto _0;
			Txt t118;
			if (g->Call(ctx,(PCV[]){t118.cv(),t117.cv()},1,10)) goto _0;
			Txt t119;
			g->AddString(Ktime_20events_20.get(),t118.get(),t119.get());
			Bool t120;
			t120=t115.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t120.cv(),t119.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t121;
			t121=0;
			Txt t122;
			t122=K03_2Dplaying.get();
			c.f.fLine=26;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t122.cv(),t121.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t123;
			c.f.fLine=27;
			if (g->Call(ctx,(PCV[]){t123.cv()},0,1466)) goto _0;
			Long t124;
			if (g->Call(ctx,(PCV[]){t124.cv()},0,459)) goto _0;
			if (g->SetMember(ctx,t123.cv(),Kmark.cv(),t124.cv())) goto _0;
		}
		c.f.fLine=28;
		{
			Long t125;
			t125=Parm<Long>(inParams,1).get();
			Long t126;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,12).cv(),t126.cv(),t125.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t127;
			t127=0==t126.get();
			Txt t128;
			t128=Kpause.get();
			Bool t129;
			t129=t127.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t129.cv(),t128.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		li=1;
		v0=20;
		asm volatile("");
		goto _6;
_8:
		{
			Num t130;
			t130=li.get();
			Num t131;
			t131=t130.get()/10;
			Num t132;
			t132=0x1.999999999999ap-4;
			c.f.fLine=30;
			Long t133;
			t133=Parm<Long>(inParams,1).get();
			Long t134;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,14).cv(),t134.cv(),t133.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t131.cv(),nullptr,(CV*)65537,t132.cv(),nullptr,(CV*)65537},3)) goto _0;
			g->Check(ctx);
			lw=t134.get();
		}
_7:
		li=li.get()+1;
_6:
		if (li.get()<=v0.get()) goto _8;
_9:
		{
			Num t137;
			t137=0;
			Num t138;
			t138=0x1.028f5c28f5c29p+0;
			c.f.fLine=32;
			Long t139;
			t139=Parm<Long>(inParams,1).get();
			Long t140;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,14).cv(),t140.cv(),t139.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t138.cv(),nullptr,(CV*)65537,t137.cv(),nullptr,(CV*)65537},3)) goto _0;
			g->Check(ctx);
			Bool t141;
			t141=0==t140.get();
			Txt t142;
			t142=Kexact_20seek.get();
			Bool t143;
			t143=t141.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t143.cv(),t142.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_5:
		{
			Obj t144;
			c.f.fLine=33;
			if (g->Call(ctx,(PCV[]){t144.cv()},0,1466)) goto _0;
			Variant t145;
			if (g->GetMember(ctx,t144.cv(),Kstep.cv(),t145.cv())) goto _0;
			Bool t146;
			if (g->OperationOnAny(ctx,6,t145.cv(),Num(5).cv(),t146.cv())) goto _0;
			if (!(t146.get())) goto _10;
		}
		{
			Obj t147;
			c.f.fLine=34;
			if (g->Call(ctx,(PCV[]){t147.cv()},0,1466)) goto _0;
			Variant t148;
			if (g->GetMember(ctx,t147.cv(),Klog.cv(),t148.cv())) goto _0;
			Variant t149;
			if (g->Call(ctx,(PCV[]){t149.cv(),t148.cv(),Kjoin.cv(),K_20.cv()},3,1498)) goto _0;
			g->Check(ctx);
			Bool t150;
			if (g->OperationOnAny(ctx,6,t149.cv(),kX$QACFAMBpA.cv(),t150.cv())) goto _0;
			Obj t151;
			if (g->Call(ctx,(PCV[]){t151.cv()},0,1466)) goto _0;
			Variant t152;
			if (g->GetMember(ctx,t151.cv(),Klog.cv(),t152.cv())) goto _0;
			Variant t153;
			if (g->Call(ctx,(PCV[]){t153.cv(),t152.cv(),Kjoin.cv(),K_20.cv()},3,1498)) goto _0;
			Variant t154;
			if (g->OperationOnAny(ctx,0,Ksequence_20.cv(),t153.cv(),t154.cv())) goto _0;
			Txt t155;
			if (!g->GetValue(ctx,(PCV[]){t155.cv(),t154.cv(),nullptr})) goto _0;
			Bool t156;
			t156=t150.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t156.cv(),t155.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=35;
		{
			Long t157;
			t157=Parm<Long>(inParams,1).get();
			Num t158;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,15).cv(),t158.cv(),t157.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Num t159;
			t159=t158.get()-0x1.028f5c28f5c29p+0;
			Num t160;
			if (g->Call(ctx,(PCV[]){t160.cv(),t159.cv()},1,99)) goto _0;
			Bool t161;
			t161=!GEqual(glob,t160.get(),0x1.0624dd2f1a9fcp-10);
			Txt t162;
			t162=Kseek_20time.get();
			Bool t163;
			t163=t161.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t163.cv(),t162.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t164;
			t164=180;
			Long t165;
			t165=320;
			Num t166;
			t166=-1;
			c.f.fLine=36;
			Long t167;
			t167=Parm<Long>(inParams,1).get();
			Pic t168;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,45).cv(),t168.cv(),t167.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t166.cv(),nullptr,(CV*)65537,t165.cv(),nullptr,(CV*)9,t164.cv(),nullptr,(CV*)9},4)) goto _0;
			g->Check(ctx);
			lp=t168.get();
		}
		{
			Ref t169;
			t169.setLocalRef(ctx,lh.cv());
			Ref t170;
			t170.setLocalRef(ctx,lw.cv());
			c.f.fLine=37;
			if (g->Call(ctx,(PCV[]){nullptr,lp.cv(),t170.cv(),t169.cv()},3,457)) goto _0;
			g->Check(ctx);
		}
		{
			Bool t171;
			t171=320==lw.get();
			Txt t172;
			t172=Kcurrent_20picture.get();
			Bool t173;
			t173=t171.get();
			c.f.fLine=38;
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t173.cv(),t172.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t174;
			t174=0;
			Txt t175;
			t175=K04_2Dframe30.get();
			c.f.fLine=39;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t175.cv(),t174.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t176;
			c.f.fLine=40;
			if (g->Call(ctx,(PCV[]){t176.cv()},0,1466)) goto _0;
			if (g->SetMember(ctx,t176.cv(),KtimeEvents.cv(),Long(0).cv())) goto _0;
		}
		{
			Long t177;
			t177=1;
			c.f.fLine=41;
			Long t178;
			t178=Parm<Long>(inParams,1).get();
			Long t179;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,30).cv(),t179.cv(),t178.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t177.cv(),nullptr,(CV*)9},2)) goto _0;
			g->Check(ctx);
			lw=t179.get();
		}
		{
			Obj t180;
			c.f.fLine=42;
			if (g->Call(ctx,(PCV[]){t180.cv()},0,1466)) goto _0;
			Variant t181;
			if (g->GetMember(ctx,t180.cv(),Ksmall.cv(),t181.cv())) goto _0;
			Long t182;
			t182=0;
			Long t183;
			if (!g->GetValue(ctx,(PCV[]){t183.cv(),t181.cv(),nullptr})) goto _0;
			Long t184;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,30).cv(),t184.cv(),t183.cv(),nullptr,(CV*)9,t182.cv(),nullptr,(CV*)9},2)) goto _0;
			g->Check(ctx);
			lw=t184.get();
		}
		{
			Ref t185;
			t185.setLocalRef(ctx,lp.cv());
			c.f.fLine=43;
			if (g->Call(ctx,(PCV[]){nullptr,t185.cv()},1,940)) goto _0;
			g->Check(ctx);
		}
		{
			Ref t186;
			t186.setLocalRef(ctx,lh.cv());
			Ref t187;
			t187.setLocalRef(ctx,lw.cv());
			c.f.fLine=44;
			if (g->Call(ctx,(PCV[]){nullptr,lp.cv(),t187.cv(),t186.cv()},3,457)) goto _0;
			g->Check(ctx);
		}
		{
			Txt t188;
			c.f.fLine=45;
			if (g->Call(ctx,(PCV[]){t188.cv(),lw.cv()},1,10)) goto _0;
			Txt t189;
			g->AddString(ko9yAWdaCIHA.get(),t188.get(),t189.get());
			Txt t190;
			g->AddString(t189.get(),Kx.get(),t190.get());
			Txt t191;
			if (g->Call(ctx,(PCV[]){t191.cv(),lh.cv()},1,10)) goto _0;
			Txt t192;
			g->AddString(t190.get(),t191.get(),t192.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t192.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t193;
			c.f.fLine=46;
			if (g->Call(ctx,(PCV[]){t193.cv()},0,1466)) goto _0;
			Variant t194;
			if (g->GetMember(ctx,t193.cv(),Kdir.cv(),t194.cv())) goto _0;
			Variant t195;
			if (g->OperationOnAny(ctx,0,t194.cv(),kVO0r1VlpRYM.cv(),t195.cv())) goto _0;
			Txt t196;
			if (!g->GetValue(ctx,(PCV[]){t196.cv(),t195.cv(),nullptr})) goto _0;
			Txt t197;
			if (g->Call(ctx,(PCV[]){t197.cv(),t196.cv()},1,1107)) goto _0;
			g->Check(ctx);
			if (g->Call(ctx,(PCV[]){nullptr,t197.cv(),lp.cv()},2,680)) goto _0;
		}
		asm volatile("");
		goto _2;
_10:
		{
			Obj t198;
			c.f.fLine=47;
			if (g->Call(ctx,(PCV[]){t198.cv()},0,1466)) goto _0;
			Variant t199;
			if (g->GetMember(ctx,t198.cv(),Kstep.cv(),t199.cv())) goto _0;
			Bool t200;
			if (g->OperationOnAny(ctx,6,t199.cv(),Num(6).cv(),t200.cv())) goto _0;
			if (!(t200.get())) goto _11;
		}
		{
			Obj t201;
			c.f.fLine=48;
			if (g->Call(ctx,(PCV[]){t201.cv()},0,1466)) goto _0;
			Variant t202;
			if (g->GetMember(ctx,t201.cv(),KtimeEvents.cv(),t202.cv())) goto _0;
			Bool t203;
			if (g->OperationOnAny(ctx,6,t202.cv(),Num(0).cv(),t203.cv())) goto _0;
			Txt t204;
			t204=kkGdO729cgdA.get();
			Bool t205;
			t205=t203.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t205.cv(),t204.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t206;
			t206=0;
			Txt t207;
			t207=K05_2Dfill.get();
			c.f.fLine=49;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t207.cv(),t206.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t208;
			t208=3;
			c.f.fLine=50;
			Long t209;
			t209=Parm<Long>(inParams,1).get();
			Long t210;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,30).cv(),t210.cv(),t209.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t208.cv(),nullptr,(CV*)9},2)) goto _0;
			g->Check(ctx);
			lw=t210.get();
		}
		asm volatile("");
		goto _2;
_11:
		{
			Obj t211;
			c.f.fLine=51;
			if (g->Call(ctx,(PCV[]){t211.cv()},0,1466)) goto _0;
			Variant t212;
			if (g->GetMember(ctx,t211.cv(),Kstep.cv(),t212.cv())) goto _0;
			Bool t213;
			if (g->OperationOnAny(ctx,6,t212.cv(),Num(7).cv(),t213.cv())) goto _0;
			if (!(t213.get())) goto _12;
		}
		{
			Long t214;
			t214=0;
			Txt t215;
			t215=K06_2Dactual.get();
			c.f.fLine=52;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t215.cv(),t214.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t216;
			t216=2;
			c.f.fLine=53;
			Long t217;
			t217=Parm<Long>(inParams,1).get();
			Long t218;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,30).cv(),t218.cv(),t217.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t216.cv(),nullptr,(CV*)9},2)) goto _0;
			g->Check(ctx);
			lw=t218.get();
		}
		{
			Ref t219;
			t219.setLocalRef(ctx,linner.cv());
			Ref t220;
			t220.setLocalRef(ctx,li.cv());
			Ref t221;
			t221.setLocalRef(ctx,lh.cv());
			Ref t222;
			t222.setLocalRef(ctx,lw.cv());
			c.f.fLine=54;
			if (g->Call(ctx,(PCV[]){nullptr,t222.cv(),t221.cv(),t220.cv(),t219.cv()},4,443)) goto _0;
			g->Check(ctx);
		}
		{
			Long t223;
			t223=li.get()+100;
			Long t224;
			t224=linner.get()-60;
			c.f.fLine=55;
			if (g->Call(ctx,(PCV[]){nullptr,lw.cv(),lh.cv(),t223.cv(),t224.cv()},4,444)) goto _0;
			g->Check(ctx);
		}
		asm volatile("");
		goto _2;
_12:
		{
			Obj t225;
			c.f.fLine=56;
			if (g->Call(ctx,(PCV[]){t225.cv()},0,1466)) goto _0;
			Variant t226;
			if (g->GetMember(ctx,t225.cv(),Kstep.cv(),t226.cv())) goto _0;
			Bool t227;
			if (g->OperationOnAny(ctx,6,t226.cv(),Num(8).cv(),t227.cv())) goto _0;
			if (!(t227.get())) goto _13;
		}
		{
			Long t228;
			t228=0;
			Txt t229;
			t229=k$dFzy53E_sM.get();
			c.f.fLine=57;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t229.cv(),t228.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t230;
			t230=0;
			c.f.fLine=58;
			Long t231;
			t231=Parm<Long>(inParams,1).get();
			Long t232;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,30).cv(),t232.cv(),t231.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t230.cv(),nullptr,(CV*)9},2)) goto _0;
			g->Check(ctx);
			lw=t232.get();
		}
		{
			Num t233;
			t233=0;
			c.f.fLine=59;
			Long t234;
			t234=Parm<Long>(inParams,1).get();
			Long t235;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,11).cv(),t235.cv(),t234.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t233.cv(),nullptr,(CV*)65537},2)) goto _0;
			g->Check(ctx);
			lw=t235.get();
		}
		c.f.fLine=60;
		if (g->Call(ctx,(PCV[]){nullptr,Long(2).cv()},1,247)) goto _0;
		g->Check(ctx);
		asm volatile("");
		goto _2;
_13:
		{
			Obj t236;
			c.f.fLine=61;
			if (g->Call(ctx,(PCV[]){t236.cv()},0,1466)) goto _0;
			Variant t237;
			if (g->GetMember(ctx,t236.cv(),Kstep.cv(),t237.cv())) goto _0;
			Bool t238;
			if (g->OperationOnAny(ctx,6,t237.cv(),Num(9).cv(),t238.cv())) goto _0;
			if (!(t238.get())) goto _14;
		}
		{
			Obj t239;
			c.f.fLine=62;
			if (g->Call(ctx,(PCV[]){t239.cv()},0,1466)) goto _0;
			Variant t240;
			if (g->Call(ctx,(PCV[]){t240.cv(),Ksecond.cv()},1,1743)) goto _0;
			g->Check(ctx);
			if (g->SetMember(ctx,t239.cv(),Ksecond.cv(),t240.cv())) goto _0;
		}
		{
			Obj t241;
			c.f.fLine=63;
			if (g->Call(ctx,(PCV[]){t241.cv()},0,1466)) goto _0;
			Variant t242;
			if (g->GetMember(ctx,t241.cv(),Ksecond.cv(),t242.cv())) goto _0;
			Txt t243;
			t243=Khevc__hlg_2Emov.get();
			Txt t244;
			proc_TEST__MEDIA(glob,ctx,1,1,(PCV[]){t243.cv()},t244.cv());
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
			Bool t245;
			t245=Bool(1).get();
			Obj t246;
			if (g->Call(ctx,(PCV[]){t246.cv(),Kloop.cv(),t245.cv()},2,1471)) goto _0;
			g->Check(ctx);
			Long t247;
			if (!g->GetValue(ctx,(PCV[]){t247.cv(),t242.cv(),nullptr})) goto _0;
			Long t248;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t248.cv(),t247.cv(),nullptr,(CV*)9,t244.cv(),nullptr,(CV*)33,t246.cv(),nullptr,(CV*)38},3)) goto _0;
			Bool t249;
			t249=0==t248.get();
			Txt t250;
			t250=Ksecond.get();
			Bool t251;
			t251=t249.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t251.cv(),t250.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_14:
		{
			Obj t252;
			c.f.fLine=64;
			if (g->Call(ctx,(PCV[]){t252.cv()},0,1466)) goto _0;
			Variant t253;
			if (g->GetMember(ctx,t252.cv(),Kstep.cv(),t253.cv())) goto _0;
			Bool t254;
			if (g->OperationOnAny(ctx,6,t253.cv(),Num(10).cv(),t254.cv())) goto _0;
			if (!(t254.get())) goto _15;
		}
		{
			Obj t255;
			c.f.fLine=65;
			if (g->Call(ctx,(PCV[]){t255.cv()},0,1466)) goto _0;
			Variant t256;
			if (g->GetMember(ctx,t255.cv(),Ksecond.cv(),t256.cv())) goto _0;
			Long t257;
			if (!g->GetValue(ctx,(PCV[]){t257.cv(),t256.cv(),nullptr})) goto _0;
			Long t258;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t258.cv(),t257.cv(),nullptr,(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t259;
			t259=3==t258.get();
			Txt t260;
			t260=kguMGTGoehj4.get();
			Bool t261;
			t261=t259.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t261.cv(),t260.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=66;
		{
			Long t262;
			t262=Parm<Long>(inParams,1).get();
			Num t263;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,15).cv(),t263.cv(),t262.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t264;
			t264=!GEqual(glob,0x1.8p+0,t263.get());
			Txt t265;
			t265=kyq2hioahRjU.get();
			Bool t266;
			t266=t264.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t266.cv(),t265.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t267;
			t267=0;
			Txt t268;
			t268=K08_2Dpage2.get();
			c.f.fLine=67;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t268.cv(),t267.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=68;
		if (g->Call(ctx,(PCV[]){nullptr,Long(1).cv()},1,247)) goto _0;
		g->Check(ctx);
		asm volatile("");
		goto _2;
_15:
		{
			Obj t269;
			c.f.fLine=69;
			if (g->Call(ctx,(PCV[]){t269.cv()},0,1466)) goto _0;
			Variant t270;
			if (g->GetMember(ctx,t269.cv(),Kstep.cv(),t270.cv())) goto _0;
			Bool t271;
			if (g->OperationOnAny(ctx,6,t270.cv(),Num(11).cv(),t271.cv())) goto _0;
			if (!(t271.get())) goto _16;
		}
		{
			Long t272;
			t272=0;
			Txt t273;
			t273=K09_2Dpage1.get();
			c.f.fLine=70;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t273.cv(),t272.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=71;
		if (g->Call(ctx,(PCV[]){nullptr,Ref((d4_enums::optyp)3).cv(),Kvideo.cv()},2,206)) goto _0;
		g->Check(ctx);
		{
			Txt t274;
			c.f.fLine=72;
			if (g->Call(ctx,(PCV[]){t274.cv(),Long(1).cv()},1,1087)) goto _0;
			g->Check(ctx);
			Txt t275;
			g->AddString(K_20_20focus_3D.get(),t274.get(),t275.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t275.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t276;
			c.f.fLine=73;
			if (g->Call(ctx,(PCV[]){t276.cv()},0,322)) goto _0;
			g->Check(ctx);
			if (g->Call(ctx,(PCV[]){nullptr,Long(32).cv(),Long(0).cv(),t276.cv()},3,465)) goto _0;
		}
		asm volatile("");
		goto _2;
_16:
		{
			Obj t277;
			c.f.fLine=74;
			if (g->Call(ctx,(PCV[]){t277.cv()},0,1466)) goto _0;
			Variant t278;
			if (g->GetMember(ctx,t277.cv(),Kstep.cv(),t278.cv())) goto _0;
			Bool t279;
			if (g->OperationOnAny(ctx,6,t278.cv(),Num(12).cv(),t279.cv())) goto _0;
			if (!(t279.get())) goto _17;
		}
		c.f.fLine=76;
		{
			Long t280;
			t280=Parm<Long>(inParams,1).get();
			Long t281;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t281.cv(),t280.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			if (4!=t281.get()) goto _18;
		}
		{
			Txt t283;
			t283=kAuXPvsRGrpQ.get();
			c.f.fLine=77;
			proc_OUT(glob,ctx,1,1,(PCV[]){t283.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Num t284;
			t284=0;
			c.f.fLine=78;
			Long t285;
			t285=Parm<Long>(inParams,1).get();
			Long t286;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,11).cv(),t286.cv(),t285.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t284.cv(),nullptr,(CV*)65537},2)) goto _0;
			g->Check(ctx);
			lw=t286.get();
		}
		asm volatile("");
		goto _19;
_18:
		{
			Txt t287;
			t287=kHHEyIEPfRac.get();
			c.f.fLine=80;
			proc_OUT(glob,ctx,1,1,(PCV[]){t287.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
_19:
		asm volatile("");
		goto _2;
_17:
		{
			Obj t288;
			c.f.fLine=82;
			if (g->Call(ctx,(PCV[]){t288.cv()},0,1466)) goto _0;
			Variant t289;
			if (g->GetMember(ctx,t288.cv(),Kstep.cv(),t289.cv())) goto _0;
			Bool t290;
			if (g->OperationOnAny(ctx,6,t289.cv(),Num(13).cv(),t290.cv())) goto _0;
			if (!(t290.get())) goto _20;
		}
		{
			Bool t291;
			t291=Bool(1).get();
			c.f.fLine=83;
			Long t292;
			t292=Parm<Long>(inParams,1).get();
			Long t293;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,28).cv(),t293.cv(),t292.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t291.cv(),nullptr,(CV*)6},2)) goto _0;
			g->Check(ctx);
			lw=t293.get();
		}
		{
			Bool t294;
			t294=Bool(0).get();
			c.f.fLine=84;
			if (g->Call(ctx,(PCV[]){nullptr,Ref((d4_enums::optyp)3).cv(),Kvideo.cv(),t294.cv()},3,603)) goto _0;
			g->Check(ctx);
		}
		asm volatile("");
		goto _2;
_20:
		{
			Obj t295;
			c.f.fLine=85;
			if (g->Call(ctx,(PCV[]){t295.cv()},0,1466)) goto _0;
			Variant t296;
			if (g->GetMember(ctx,t295.cv(),Kstep.cv(),t296.cv())) goto _0;
			Bool t297;
			if (g->OperationOnAny(ctx,6,t296.cv(),Num(14).cv(),t297.cv())) goto _0;
			if (!(t297.get())) goto _21;
		}
		{
			Long t298;
			t298=0;
			Txt t299;
			t299=K10_2Dhidden.get();
			c.f.fLine=86;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t299.cv(),t298.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Bool t300;
			t300=Bool(1).get();
			c.f.fLine=87;
			if (g->Call(ctx,(PCV[]){nullptr,Ref((d4_enums::optyp)3).cv(),Kvideo.cv(),t300.cv()},3,603)) goto _0;
			g->Check(ctx);
		}
		{
			Obj t301;
			c.f.fLine=88;
			if (g->Call(ctx,(PCV[]){t301.cv()},0,1466)) goto _0;
			Long t302;
			if (g->Call(ctx,(PCV[]){t302.cv()},0,459)) goto _0;
			if (g->SetMember(ctx,t301.cv(),Kmark.cv(),t302.cv())) goto _0;
		}
		{
			Bool t303;
			t303=Bool(1).get();
			c.f.fLine=89;
			Long t304;
			t304=Parm<Long>(inParams,1).get();
			Long t305;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,33).cv(),t305.cv(),t304.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t303.cv(),nullptr,(CV*)6},2)) goto _0;
			g->Check(ctx);
			Bool t306;
			t306=0==t305.get();
			Txt t307;
			t307=Kfullscreen.get();
			Bool t308;
			t308=t306.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t308.cv(),t307.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=90;
		{
			Long t309;
			t309=Parm<Long>(inParams,1).get();
			Long t310;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,34).cv(),t310.cv(),t309.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t311;
			t311=0==t310.get();
			Txt t312;
			t312=kQaHcx8VrdCY.get();
			Bool t313;
			t313=t311.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t313.cv(),t312.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Num t314;
			t314=0;
			c.f.fLine=91;
			Long t315;
			t315=Parm<Long>(inParams,1).get();
			Long t316;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,11).cv(),t316.cv(),t315.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t314.cv(),nullptr,(CV*)65537},2)) goto _0;
			g->Check(ctx);
			lw=t316.get();
		}
		asm volatile("");
		goto _2;
_21:
		{
			Obj t317;
			c.f.fLine=92;
			if (g->Call(ctx,(PCV[]){t317.cv()},0,1466)) goto _0;
			Variant t318;
			if (g->GetMember(ctx,t317.cv(),Kstep.cv(),t318.cv())) goto _0;
			Bool t319;
			if (g->OperationOnAny(ctx,6,t318.cv(),Num(17).cv(),t319.cv())) goto _0;
			if (!(t319.get())) goto _22;
		}
		c.f.fLine=93;
		{
			Long t320;
			t320=Parm<Long>(inParams,1).get();
			Long t321;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,34).cv(),t321.cv(),t320.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t322;
			t322=1==t321.get();
			Txt t323;
			t323=kR$y5VUEjT0c.get();
			Bool t324;
			t324=t322.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t324.cv(),t323.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t325;
			t325=1;
			Txt t326;
			t326=K11_2Dfullscreen.get();
			c.f.fLine=94;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t326.cv(),t325.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Txt t327;
			c.f.fLine=95;
			if (g->Call(ctx,(PCV[]){t327.cv(),Long(27).cv()},1,90)) goto _0;
			Long t328;
			t328=2053;
			Txt t329;
			if (g->CallPlugin(ctx,(PCV[]){Ref(2,24).cv(),t329.cv(),t328.cv(),nullptr,(CV*)9,t327.cv(),nullptr,(CV*)33},2)) goto _0;
			g->Check(ctx);
			Txt t330;
			g->AddString(K_20_20.get(),t329.get(),t330.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t330.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_22:
		{
			Obj t331;
			c.f.fLine=96;
			if (g->Call(ctx,(PCV[]){t331.cv()},0,1466)) goto _0;
			Variant t332;
			if (g->GetMember(ctx,t331.cv(),Kstep.cv(),t332.cv())) goto _0;
			Bool t333;
			if (g->OperationOnAny(ctx,6,t332.cv(),Num(18).cv(),t333.cv())) goto _0;
			if (!(t333.get())) goto _23;
		}
		c.f.fLine=97;
		{
			Long t334;
			t334=Parm<Long>(inParams,1).get();
			Long t335;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,34).cv(),t335.cv(),t334.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t336;
			t336=0==t335.get();
			Txt t337;
			t337=Kleft_20fullscreen.get();
			Bool t338;
			t338=t336.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t338.cv(),t337.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t339;
			c.f.fLine=98;
			if (g->Call(ctx,(PCV[]){t339.cv()},0,1466)) goto _0;
			Variant t340;
			if (g->GetMember(ctx,t339.cv(),Klog.cv(),t340.cv())) goto _0;
			Variant t341;
			if (g->Call(ctx,(PCV[]){t341.cv(),t340.cv(),KcountValues.cv(),kLX01phJVt9w.cv()},3,1498)) goto _0;
			g->Check(ctx);
			Bool t342;
			if (g->OperationOnAny(ctx,6,t341.cv(),Num(2).cv(),t342.cv())) goto _0;
			Txt t343;
			t343=khiDrkR2pzLs.get();
			Bool t344;
			t344=t342.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t344.cv(),t343.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t345;
			t345=0;
			Txt t346;
			t346=kPKDJ6WfQGLY.get();
			c.f.fLine=99;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t346.cv(),t345.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=100;
		if (g->Call(ctx,(PCV[]){nullptr,Ref((d4_enums::optyp)3).cv(),Kvideo.cv(),Long(0).cv(),Long(40).cv()},4,664)) goto _0;
		g->Check(ctx);
		{
			Obj t347;
			c.f.fLine=101;
			if (g->Call(ctx,(PCV[]){t347.cv()},0,1466)) goto _0;
			Col t348;
			if (g->Call(ctx,(PCV[]){t348.cv()},0,1472)) goto _0;
			g->Check(ctx);
			if (g->SetMember(ctx,t347.cv(),Klog.cv(),t348.cv())) goto _0;
		}
		{
			Txt t349;
			t349=Kh264_2Emkv.get();
			Txt t350;
			c.f.fLine=102;
			proc_TEST__MEDIA(glob,ctx,1,1,(PCV[]){t349.cv()},t350.cv());
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
			Obj t351;
			Long t352;
			t352=Parm<Long>(inParams,1).get();
			Long t353;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t353.cv(),t352.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t350.cv(),nullptr,(CV*)33,t351.cv(),nullptr,(CV*)38},3)) goto _0;
			g->Check(ctx);
			Bool t354;
			t354=0==t353.get();
			Txt t355;
			t355=kaKP5LA7xc1Q.get();
			Bool t356;
			t356=t354.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t356.cv(),t355.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_23:
		{
			Obj t357;
			c.f.fLine=103;
			if (g->Call(ctx,(PCV[]){t357.cv()},0,1466)) goto _0;
			Variant t358;
			if (g->GetMember(ctx,t357.cv(),Kstep.cv(),t358.cv())) goto _0;
			Bool t359;
			if (g->OperationOnAny(ctx,6,t358.cv(),Num(19).cv(),t359.cv())) goto _0;
			if (!(t359.get())) goto _24;
		}
		c.f.fLine=104;
		{
			Long t360;
			t360=Parm<Long>(inParams,1).get();
			Long t361;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,24).cv(),t361.cv(),t360.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Bool t362;
			t362=7==t361.get();
			Obj t363;
			if (g->Call(ctx,(PCV[]){t363.cv()},0,1466)) goto _0;
			Variant t364;
			if (g->GetMember(ctx,t363.cv(),Klog.cv(),t364.cv())) goto _0;
			Variant t365;
			if (g->Call(ctx,(PCV[]){t365.cv(),t364.cv(),Kjoin.cv(),K_20.cv()},3,1498)) goto _0;
			Bool t366;
			if (g->OperationOnAny(ctx,6,t365.cv(),Kerror.cv(),t366.cv())) goto _0;
			Bool t367;
			t367=t362.get()&&t366.get();
			Txt t368;
			t368=kqWSvkBORew4.get();
			Bool t369;
			t369=t367.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t369.cv(),t368.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=105;
		{
			Long t370;
			t370=Parm<Long>(inParams,1).get();
			Obj t371;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,50).cv(),t371.cv(),t370.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Txt t372;
			if (g->Call(ctx,(PCV[]){t372.cv(),t371.cv()},1,1217)) goto _0;
			Txt t373;
			g->AddString(K_20_20.get(),t372.get(),t373.get());
			proc_OUT(glob,ctx,1,1,(PCV[]){t373.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=106;
		{
			Long t374;
			t374=Parm<Long>(inParams,1).get();
			Obj t375;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,50).cv(),t375.cv(),t374.cv(),Parm<Long>(inParams,1).cv(),(CV*)9},1)) goto _0;
			g->Check(ctx);
			Variant t376;
			if (g->GetMember(ctx,t375.cv(),Kcode.cv(),t376.cv())) goto _0;
			Bool t377;
			if (g->OperationOnAny(ctx,6,t376.cv(),Long(4).cv(),t377.cv())) goto _0;
			Txt t378;
			t378=Kerror_20code.get();
			Bool t379;
			t379=t377.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t379.cv(),t378.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Long t380;
			t380=0;
			Txt t381;
			t381=K13_2Derror_2Dmoved.get();
			c.f.fLine=107;
			proc_GUI__CAPTURE(glob,ctx,2,2,(PCV[]){t381.cv(),t380.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		{
			Obj t382;
			c.f.fLine=108;
			if (g->Call(ctx,(PCV[]){t382.cv()},0,1466)) goto _0;
			Bool t383;
			t383=Bool(1).get();
			if (g->SetMember(ctx,t382.cv(),KcloseOnEnd.cv(),t383.cv())) goto _0;
		}
		{
			Obj t384;
			c.f.fLine=109;
			if (g->Call(ctx,(PCV[]){t384.cv()},0,1466)) goto _0;
			Variant t385;
			if (g->GetMember(ctx,t384.cv(),Kmovie.cv(),t385.cv())) goto _0;
			Bool t386;
			t386=Bool(1).get();
			Bool t387;
			t387=Bool(1).get();
			Obj t388;
			if (g->Call(ctx,(PCV[]){t388.cv(),Kautoplay.cv(),t387.cv(),KstartTime.cv(),Num(0x1.3p+3).cv(),Kmuted.cv(),t386.cv()},6,1471)) goto _0;
			g->Check(ctx);
			Txt t389;
			if (!g->GetValue(ctx,(PCV[]){t389.cv(),t385.cv(),nullptr})) goto _0;
			Long t390;
			t390=Parm<Long>(inParams,1).get();
			Long t391;
			if (g->CallPlugin(ctx,(PCV[]){Ref(1,4).cv(),t391.cv(),t390.cv(),Parm<Long>(inParams,1).cv(),(CV*)9,t389.cv(),nullptr,(CV*)33,t388.cv(),nullptr,(CV*)38},3)) goto _0;
			Bool t392;
			t392=0==t391.get();
			Txt t393;
			t393=Kreopen.get();
			Bool t394;
			t394=t392.get();
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t394.cv(),t393.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		asm volatile("");
		goto _2;
_24:
		{
			Obj t395;
			c.f.fLine=110;
			if (g->Call(ctx,(PCV[]){t395.cv()},0,1466)) goto _0;
			Variant t396;
			if (g->GetMember(ctx,t395.cv(),Kstep.cv(),t396.cv())) goto _0;
			Bool t397;
			if (g->OperationOnAny(ctx,6,t396.cv(),Num(23).cv(),t397.cv())) goto _0;
			if (!(t397.get())) goto _25;
		}
		{
			Txt t398;
			t398=kTq5IIYVDtVM.get();
			Bool t399;
			t399=Bool(0).get();
			c.f.fLine=111;
			proc_TEST__CHECK(glob,ctx,2,2,(PCV[]){t399.cv(),t398.cv()},nullptr);
			if (ctx->checkPendingErrors) g->CheckErr(ctx,0);
			if (ctx->doingAbort) goto _0;
		}
		c.f.fLine=112;
		if (g->Call(ctx,(PCV[]){nullptr},0,270)) goto _0;
		g->Check(ctx);
		asm volatile("");
		goto _2;
_25:
_2:
_0:
_1:
;
	}

}
