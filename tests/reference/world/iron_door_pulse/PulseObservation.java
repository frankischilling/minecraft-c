import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

/** Prepared circuit, genuine controller activation and ordinary scheduled drain. */
public final class PulseObservation {
    static final String[] OPERATIONS={"press","repeat","drain0","time19","drain19","time20","drain20","drain20_again"};
    static final List<Object> events=new ArrayList<>();
    static TreeSet<?> ordered;static Set<?> membership;static os controller;
    static List<Object> tail(){return List.of(DoorObservation.world.e(10,64,8),DoorObservation.world.e(8,64,8),DoorObservation.world.e(8,65,8));}
    static final class Observer implements pm {
        void add(Object...values){List<Object> value=new ArrayList<>(Arrays.asList(values));value.addAll(tail());events.add(value);}
        public void a(int x,int y,int z){add("cell",x,y,z);}
        public void b(int x,int y,int z,int a,int b,int c){add("range",x,y,z,a,b,c);}
        public void a(String n,double x,double y,double z,float volume,float pitch){add("sound",n,DoorObservation.d(x),DoorObservation.d(y),DoorObservation.d(z),String.format(Locale.ROOT,"%08x",Float.floatToRawIntBits(volume)),String.format(Locale.ROOT,"%08x",Float.floatToRawIntBits(pitch)));}
        public void a(gs actor,int effect,int x,int y,int z,int data){add("level",actor==DoorObservation.player?"same":actor==null?"null":"other",effect,x,y,z,data);}
        public void a(sn e){add("add",e.getClass().getName());}public void b(sn e){add("remove",e.getClass().getName());}
        public void a(String n,double x,double y,double z,double a,double b,double c){add("particle",n);}
        public void e(){add("refresh");}public void a(String n,int x,int y,int z){add("record",n,x,y,z);}public void a(int x,int y,int z,ow e){add("tile",x,y,z);}
    }
    static Object state()throws Exception{
        List<Object> cells=new ArrayList<>(),queue=new ArrayList<>();
        for(int[] c:new int[][]{{8,63,8},{8,64,8},{8,65,8},{9,64,8},{10,64,8}})cells.add(List.of(c[0],c[1],c[2],DoorObservation.world.a(c[0],c[1],c[2]),DoorObservation.world.e(c[0],c[1],c[2])));
        for(Object value:ordered){qy q=(qy)value;queue.add(List.of(q.a,q.b,q.c,q.d,q.e));}
        DoorObservation.need(ordered.size()==membership.size()&&membership.containsAll(ordered),"actual scheduled structures agree");
        return DoorObservation.map("time",DoorObservation.world.t(),"loaded",DoorObservation.world.a(2,56,0,18,72,16),"cells",cells,"scheduled",queue,"membership",membership.size(),"world_random",DoorObservation.random(DoorObservation.world.r),"player_random",DoorObservation.random(DoorObservation.player.bs),"item_random",DoorObservation.random(DoorObservation.itemRandom),"editing",DoorObservation.world.o,"remote",DoorObservation.world.B,"selected_empty",DoorObservation.inventory.a[DoorObservation.inventory.c]==null,"events",new ArrayList<>(events));
    }
    static void setup()throws Exception{
        DoorObservation.setup(new int[]{0,0,1,1,0,63,0,1,0,0,0,1});
        for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z)DoorObservation.need(DoorObservation.world.c(x,z).getClass()==lm.class,"actual loaded Chunk");
        Arrays.fill(DoorObservation.chunk.b,(byte)0);Arrays.fill(DoorObservation.chunk.e.a,(byte)0);Arrays.fill(DoorObservation.chunk.f.a,(byte)0);Arrays.fill(DoorObservation.chunk.g.a,(byte)0);Arrays.fill(DoorObservation.chunk.h,(byte)64);DoorObservation.chunk.i=64;
        for(int x=0;x<16;++x)for(int z=0;z<16;++z){DoorObservation.cell(x,63,z,1,0);for(int y=64;y<128;++y){int index=DoorObservation.index(x,y,z);DoorObservation.chunk.f.a[index>>1]|=(byte)(15<<((index&1)*4));}}
        DoorObservation.need(((hu)gm.az).a(DoorObservation.stack,DoorObservation.player,DoorObservation.world,8,63,8,1),"actual HU pair preparation");
        DoorObservation.cell(9,64,8,5,0);DoorObservation.cell(10,64,8,77,1);DoorObservation.inventory.a[0]=null;
        ((List<?>)DoorObservation.get(DoorObservation.world,fd.class,"u")).clear();DoorObservation.world.a(new Observer());
        ordered=(TreeSet<?>)DoorObservation.get(DoorObservation.world,fd.class,"E");membership=(Set<?>)DoorObservation.get(DoorObservation.world,fd.class,"F");ordered.clear();membership.clear();DoorObservation.light.clear();events.clear();
        DoorObservation.world.a=false;DoorObservation.world.o=false;DoorObservation.world.B=false;DoorObservation.world.a(0L);DoorObservation.world.r.setSeed(2468);DoorObservation.player.bs.setSeed(38);DoorObservation.itemRandom.setSeed(37);DoorObservation.shared.setSeed(0);controller=new os(DoorObservation.app);
        DoorObservation.need(DoorObservation.world.a(2,56,0,18,72,16),"ordinary scheduler range is genuinely loaded");
    }
    @SuppressWarnings("removal")public static void main(String[]args)throws Exception{
        DoorObservation.need(args.length==4,"archive work profiles classes");DoorObservation.archive=Path.of(args[0]).toRealPath();DoorObservation.directory=Path.of(args[1]).toRealPath();System.setSecurityManager(new DoorObservation.Guard());DoorObservation.bind(Path.of(args[3]));
        DoorObservation.need(Files.readString(Path.of(args[2]),StandardCharsets.US_ASCII).equals("0\n"),"one literal circuit profile");
        try{DoorObservation.bootstrap();setup();for(int step=0;step<OPERATIONS.length;++step){Object before=state();Object result=null;boolean returned=false;String exception="NONE",message=null;List<String>frames=new ArrayList<>();DoorObservation.active=step;
            try{if(step==0||step==1)result=controller.a(DoorObservation.player,DoorObservation.world,(iz)null,10,64,8,5);else if(step==3)DoorObservation.world.a(19L);else if(step==5)DoorObservation.world.a(20L);else result=DoorObservation.world.a(false);returned=true;}
            catch(Throwable failure){exception=failure.getClass().getName().replace('.','/');message=failure.getMessage();for(StackTraceElement frame:failure.getStackTrace()){if(frame.getClassName().equals("PulseObservation")&&frame.getMethodName().equals("main"))break;frames.add(frame.getClassName()+"."+frame.getMethodName());}}finally{DoorObservation.active=-1;}
            System.out.println("IRON_DOOR_PULSE "+ConstructorJson.json(DoorObservation.map("schema","IRON_DOOR_PULSE_RAW_V1","step",step,"operation",OPERATIONS[step],"returned",returned,"result",result,"exception",exception,"exception_message",message,"exception_frames",frames,"before",before,"after",state())));DoorObservation.need(returned,"complete original sequence");}
            DoorObservation.need(DoorObservation.network==0&&DoorObservation.nativeLinks==0&&DoorObservation.rejectedWrites==0&&DoorObservation.execs==0,"effect guards");System.out.println("IRON_DOOR_PULSE_COMPLETE profiles=1 calls=8 network=0 native=0 rejected_writes=0 exec=0 ticks=0 GUI=0 forced_release=0");
        }finally{if(DoorObservation.writer!=null)DoorObservation.workers();if(DoorObservation.app!=null){DoorObservation.app.J=false;for(Thread t:Thread.getAllStackTraces().keySet())if(t.getName().equals("Timer hack thread")){t.interrupt();t.join(2000);DoorObservation.need(!t.isAlive(),"Timer retirement");}}}
    }
}
