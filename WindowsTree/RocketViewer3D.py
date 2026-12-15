import os
import numpy as np
import pyqtgraph.opengl as gl
from PyQt5.QtCore import QTimer

class RocketViewer3D(gl.GLViewWidget):
    def __init__(self, parent=None, obj_path="foguete.obj"):
        super().__init__(parent)
        self.setBackgroundColor('#6F6F6F')
        self.setCameraPosition(distance=150, elevation=30, azimuth=45)
        
        # Ângulos alvo (recebidos da serial)
        self.target_roll = 0.0
        self.target_pitch = 0.0
        self.target_yaw = 0.0

        # Ângulos atuais (suavizados)
        self.current_roll = 0.0
        self.current_pitch = 0.0
        self.current_yaw = 0.0

        # Timer inteligente: começa desligado. Só liga quando há novos dados para animar.
        self.anim_timer = QTimer(self)
        self.anim_timer.timeout.connect(self._smooth_step)
        
        self.load_model(obj_path)

    def load_model(self, filepath):
        try:
            print(f"Tentando carregar modelo 3D otimizado de: {os.path.abspath(filepath)}")
            if not os.path.exists(filepath):
                print(f"ERRO: Arquivo '{filepath}' não encontrado no caminho absoluto.")
                return

            base_dir = os.path.dirname(filepath)
            vertices = []
            materials = {}
            current_material = "default"
            material_faces = {}

            materials["default"] = (0.85, 0.88, 0.92, 1.0)
            material_faces["default"] = []

            # 1. Lê arquivo .mtl se existir
            mtl_path = None
            with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
                for line in f:
                    line = line.strip()
                    if line.startswith('mtllib'):
                        parts = line.split(maxsplit=1)
                        if len(parts) > 1:
                            potential_mtl = os.path.join(base_dir, parts[1].strip())
                            if os.path.exists(potential_mtl):
                                mtl_path = potential_mtl
                                break

            if not mtl_path:
                base_name = os.path.splitext(os.path.basename(filepath))[0]
                potential_mtl = os.path.join(base_dir, base_name + ".mtl")
                if os.path.exists(potential_mtl):
                    mtl_path = potential_mtl

            if mtl_path and os.path.exists(mtl_path):
                active_mat = None
                with open(mtl_path, 'r', encoding='utf-8', errors='ignore') as mf:
                    for line in mf:
                        line = line.strip()
                        if line.startswith('newmtl'):
                            parts = line.split(maxsplit=1)
                            if len(parts) > 1:
                                active_mat = parts[1].strip()
                                materials[active_mat] = (0.85, 0.88, 0.92, 1.0)
                        elif line.startswith('Kd') and active_mat:
                            parts = line.split()
                            if len(parts) >= 4:
                                r, g, b = float(parts[1]), float(parts[2]), float(parts[3])
                                materials[active_mat] = (r, g, b, 1.0)

            # 2. Lê o .obj
            with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
                for line in f:
                    line = line.strip()
                    if not line or line.startswith('#'):
                        continue
                    
                    parts = line.split()
                    if parts[0] == 'v':
                        vertices.append([float(parts[1]), float(parts[2]), float(parts[3])])
                    elif parts[0] == 'usemtl':
                        if len(parts) > 1:
                            current_material = parts[1].strip()
                            if current_material not in material_faces:
                                material_faces[current_material] = []
                    elif parts[0] == 'f':
                        face_indices = []
                        for p in parts[1:]:
                            idx = int(p.split('/')[0]) - 1
                            face_indices.append(idx)
                        
                        if len(face_indices) >= 3:
                            if current_material not in material_faces:
                                material_faces[current_material] = []
                            for i in range(1, len(face_indices) - 1):
                                material_faces[current_material].append([face_indices[0], face_indices[i], face_indices[i+1]])

            if not vertices:
                print("ERRO: O arquivo .obj não contém vértices.")
                return

            points = np.array(vertices, dtype=float)

            # Centraliza e normaliza
            centroid = np.mean(points, axis=0)
            max_distance = np.max(np.linalg.norm(points - centroid, axis=1))
            scale_factor = 50.0 / max_distance if max_distance > 0 else 1.0
            points_normalized = (points - centroid) * scale_factor

            self.rocket_items = []

            # 3. Processa os materiais com OTIMIZAÇÃO DE PERFORMANCE (smooth=False, shader='shaded')
            for mat_name, faces in material_faces.items():
                if not faces:
                    continue
                
                faces_array = np.array(faces, dtype=int)
                
                mat_lower = mat_name.lower()
                if 'quina' in mat_lower or 'borda' in mat_lower or 'edge' in mat_lower or 'corner' in mat_lower:
                    color = (1.0, 0.0, 0.0, 1.0)
                else:
                    color = materials.get(mat_name, (0.85, 0.88, 0.92, 1.0))

                mesh_data = gl.MeshData(vertexes=points_normalized, faces=faces_array)
                item = gl.GLMeshItem(
                    meshdata=mesh_data,
                    smooth=False,                 # Desativa interpolação pesada (enorme ganho de GPU)
                    color=color,  
                    shader='balloon',              # Shader leve padrão (substituiu o 'balloon' pesado)
                    glOptions='opaque'
                )
                self.addItem(item)
                self.rocket_items.append(item)

            print("Modelo 3D otimizado carregado com sucesso!")
            
        except Exception as e:
            print(f"ERRO crítico ao carregar o modelo 3D: {e}")
            import traceback
            traceback.print_exc()

    def update_orientation(self, roll, pitch, yaw):
        # Atribui os valores alvo novos
        self.target_roll = roll
        self.target_pitch = pitch
        self.target_yaw = yaw

        # Aciona o timer inteligente apenas se ele já não estiver rodando
        if not self.anim_timer.isActive():
            self.anim_timer.start(16)

    def _smooth_step(self):
        # Interpolação linear suave (LERP)
        factor = 0.15 
        
        diff_roll = self.target_roll - self.current_roll
        diff_pitch = self.target_pitch - self.current_pitch
        diff_yaw = self.target_yaw - self.current_yaw

        self.current_roll += diff_roll * factor
        self.current_pitch += diff_pitch * factor
        self.current_yaw += diff_yaw * factor

        if hasattr(self, 'rocket_items'):
            for item in self.rocket_items:
                item.resetTransform()
                # Alinhamento base do objeto .obj
                item.rotate(90, 0, 1, 0)
                item.rotate(90, 1, 0, 0)
                
                # Aplica os ângulos suavizados
                item.rotate(self.current_yaw, 0, 0, 1)   # Z
                item.rotate(self.current_pitch, 0, 1, 0) # Y
                item.rotate(self.current_roll, 1, 0, 0)  # X

            # Força a atualização da tela 3D
            self.update()

        # Condição de parada automática do timer: se já estagnou perto do alvo, desliga o timer para poupar CPU
        if abs(diff_roll) < 0.05 and abs(diff_pitch) < 0.05 and abs(diff_yaw) < 0.05:
            self.current_roll = self.target_roll
            self.current_pitch = self.target_pitch
            self.current_yaw = self.target_yaw
            self.anim_timer.stop() # Descansa a CPU quando o foguete estiver estável