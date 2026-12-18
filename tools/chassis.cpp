#include "mesh.hpp"
int main() {
    auto m = ik::frame();
    for (auto i : m.idx) {
        auto &v = m.v[i];
        std::cout << v.p.x << " " << -v.p.z << " " << v.p.y << " " << v.c.x << " " << v.c.y << " " << v.c.z
                  << " " << v.mat << "\n";
    }
}
