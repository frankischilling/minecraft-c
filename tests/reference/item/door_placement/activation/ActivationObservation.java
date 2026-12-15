import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

/** Actual LE activation and left-click on a genuinely placed Door. */
public final class ActivationObservation {
    static int fault;
    static List<Object> cells(){List<Object>a=new ArrayList<>();for(int x=7;x<=9;++x)for(int z=7;z<=9;++z)for(int y=63;y<=(x==8&&z==8?76:65);++y)a.add(List.of(x,y,z,DoorObservation.id(x,y,z),DoorObservation.meta(x,y,z)));return a;}
    static Object state()throws Exception{@SuppressWarnings("unchecked")Map<String,Object>v=(Map<String,Object>)DoorObservation.state();v.put("cells",cells());return v;}
    static final class Observer implements pm {
        final DoorObservation.Observer base=new DoorObservation.Observer();
        public void a(int x,int y,int z){base.a(x,y,z);}public void b(int x,int y,int z,int a,int b,int c){base.b(x,y,z,a,b,c);}
        public void a(String n,double x,double y,double z,float v,float p){base.a(n,x,y,z,v,p);}public void a(sn e){base.a(e);}public void b(sn e){base.b(e);}
        public void a(String n,double x,double y,double z,double a,double b,double c){base.a(n,x,y,z,a,b,c);}public void e(){base.e();}public void a(String n,int x,int y,int z){base.a(n,x,y,z);}public void a(int x,int y,int z,ow e){base.a(x,y,z,e);}
        public void a(gs actor,int event,int x,int y,int z,int data){DoorObservation.events.add(List.of("level",actor==DoorObservation.player?"same":actor==null?"null":"other",event,x,y,z,data));if(fault==5)throw new IllegalStateException("authored Door level observer failure");}
    }
    static void setup(int[]p)throws Exception{
        int[]input={p[0],0,p[2],1,0,63,0,1,0,0,0,1};DoorObservation.setup(input);int block=p[2]==0?64:71;
        hu item=(hu)(p[2]==0?gm.at:gm.az);
        DoorObservation.need(item.a(DoorObservation.stack,DoorObservation.player,DoorObservation.world,8,63,8,1),"actual HU pair preparation");
        DoorObservation.stack.a=1;
        DoorObservation.cell(8,64,8,p[5]==2?0:block,p[5]==2?0:p[3]);
        for(int y=65;y<=76;++y)DoorObservation.cell(8,y,8,p[5]!=1&&y<=64+p[11]?block:0,p[5]!=1&&y<=64+p[11]?p[3]+8:0);
        DoorObservation.light.clear();DoorObservation.events.clear();DoorObservation.world.B=p[6]!=0;DoorObservation.chunk.o=false;
        fault=p[9];DoorObservation.fault=fault==3?5:fault==4?4:0;
        ((List<?>)DoorObservation.get(DoorObservation.world,fd.class,"u")).clear();DoorObservation.world.a(new Observer());
    }
    @SuppressWarnings("removal")public static void main(String[]args)throws Exception{
        DoorObservation.need(args.length==4,"archive work profiles classes");DoorObservation.archive=Path.of(args[0]).toRealPath();DoorObservation.directory=Path.of(args[1]).toRealPath();System.setSecurityManager(new DoorObservation.Guard());DoorObservation.bind(Path.of(args[3]));int count=0,calls=0;
        try{DoorObservation.bootstrap();for(String line:Files.readAllLines(Path.of(args[2]),StandardCharsets.US_ASCII)){int[]p=Arrays.stream(line.split(" ")).mapToInt(Integer::parseInt).toArray();DoorObservation.need(p.length==12&&p[0]==count,"ordered activation profiles");setup(p);
            for(int step=0;step<p[10];++step){Object before=state();Boolean result=null;boolean returned=false;String exception="NONE",message=null;List<String>frames=new ArrayList<>();DoorObservation.active=calls;
                try{uu door=p[2]==0?uu.aF:uu.aM;fd world=p[7]==0?DoorObservation.world:null;gs player=p[8]==0?DoorObservation.player:null;if(p[1]==0)result=door.a(world,8,64+p[4],8,player);else door.b(world,8,64+p[4],8,player);returned=true;}
                catch(Throwable failure){exception=failure.getClass().getName().replace('.','/');message=failure.getMessage();for(StackTraceElement f:failure.getStackTrace()){if(f.getClassName().equals("ActivationObservation")&&f.getMethodName().equals("main"))break;frames.add(f.getClassName()+"."+f.getMethodName());}}finally{DoorObservation.active=-1;}
                List<Integer>input=new ArrayList<>();for(int v:p)input.add(v);System.out.println("DOOR_ACT "+ConstructorJson.json(DoorObservation.map("schema","DOOR_ACT_RAW_V1","call",calls,"case",count,"step",step,"input",input,"returned",returned,"result",result,"exception",exception,"exception_message",message,"exception_frames",frames,"before",before,"after",state())));++calls;}
            ++count;DoorObservation.player=null;DoorObservation.world=null;DoorObservation.chunk=null;if(count%4==0)System.gc();}
            DoorObservation.need(DoorObservation.network==0&&DoorObservation.nativeLinks==0&&DoorObservation.rejectedWrites==0&&DoorObservation.execs==0,"activation effect guards");System.out.println("DOOR_ACT_COMPLETE cases="+count+" calls="+calls+" network=0 native=0 rejected_writes=0 exec=0 ticks=0 GUI=0");
        }finally{if(DoorObservation.writer!=null)DoorObservation.workers();if(DoorObservation.app!=null){DoorObservation.app.J=false;for(Thread t:Thread.getAllStackTraces().keySet())if(t.getName().equals("Timer hack thread")){t.interrupt();t.join(2000);DoorObservation.need(!t.isAlive(),"Timer retirement");}}}
    }
}
