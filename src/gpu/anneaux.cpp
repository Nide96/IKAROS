// Director's camera for the offline prologue. No desktop capture, clocks or controller input.
#define IKAROS_DIRECTOR_GATE
#define main ikaros_game_entry
#include "main.cpp"
#undef main
#include <filesystem>

int main(int argc, char **argv) try {
    using namespace ik;
    using namespace ik::gpu;
    if (argc != 2 || (std::string_view(argv[1]) != "--apercus-lac" &&
                      std::string_view(argv[1]) != "--apercus-perth" &&
                      std::string_view(argv[1]) != "--apercus-paris"))
        throw std::runtime_error("Choisir un décor");
    Options options(argc, argv);
    const std::string city = std::string(argv[1]).substr(10);
    std::ifstream path(city+".camera");
    if (!path) throw std::runtime_error("Trajectoire absente " + city);
    std::filesystem::create_directories("captures");
    Display d;
    d.init(true, true, false, true, false);
    Game game(d,options);
    auto& p = game.pilot;
    auto& r = game.draw;
    if (!d.offscreen || d.window || d.color!=SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM ||
        !r.medium || !r.taa || r.samples!=SDL_GPU_SAMPLECOUNT_4 || !p.traffic ||
        r.budget.profile!=Budget::Extreme110) throw std::runtime_error("Réglages de tournage incorrects");
    p.hud=false;
    p.christmas=false;
    p.weather=0;
    p.selectCamera(1);
    p.f.streetOffset=0;
    FlightMovie movie("inspection-anneaux-"+city);
    FlightCapture capture(d.dev,d.color,movie);
    movie.start(true);
    int nf=0, light=0;
    V pos,dir,vertical;
    double clock, fov;
    std::string name,last;
    while(path>>name>>light>>clock>>pos.x>>pos.y>>pos.z>>dir.x>>dir.y>>dir.z>>
          vertical.x>>vertical.y>>vertical.z>>fov) {
        if (!std::isfinite(glm::length(pos)) || std::abs(glm::length(dir)-1.)>.001 ||
            std::abs(glm::length(vertical)-1.)>.001 || std::abs(glm::dot(dir,vertical))>.001 ||
            light<0 || light>2 || !(fov>9 && fov<120) || !(clock>=0) || ++nf>4200)
            throw std::runtime_error("Caméra incorrecte");
        p.lighting=light;
        p.f.a.p=pos;
        p.f.a.q=glm::quatLookAtRH(dir,vertical);
        p.f.a.rpm=10800;
        p.f.a.v=V(0);
        p.observePose(p.f.a,clock);
        p.eye=F(pos);
        p.dir=F(dir);
        p.vertical=F(vertical);
        p.fov=float(fov);
        if(name!=last) {
            std::cout<<"Prise • "<<name<<" • "<<nf<<std::endl;
            for(int j=0;j<35;j++) if(!game.frame(true)) throw std::runtime_error("Préchauffage interrompu");
            last=name;
        }
        if(!game.frame(true,{},false,0,nullptr,&capture)) throw std::runtime_error("Prise interrompue");
        if(r.activeExtents()!=std::array<unsigned,4>{2112,1320,2112,1320} ||
           r.renderPercent()!=110 || r.reflectionPercent()!=110 || r.activeShadowSide()!=3072)
            throw std::runtime_error("Définition inattendue");
    }
    movie.close();
    if(!path.eof() || !nf) throw std::runtime_error("Trajectoire tronquée");
    d.verify(true);
    std::ofstream out(city+".txt");
    out<<"IKAROS 0.70.0-rc.1 • "<<city<<" • Vulkan • "<<d.renderer<<" • "<<d.driver<<" • "<<d.video<<"\n"
       <<"Hors écran • 1920x1200 • Extrême 110 % • 2112x1320 • reflets 110 % • TAA • MSAA 4x\n"
       <<nf<<" images • sans chronométrage\n";
    if(!out.flush())throw std::runtime_error("Rapport incomplet");
    return 0;
} catch(const std::exception& e) {std::cerr<<e.what()<<std::endl;return 1;}
