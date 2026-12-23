xof 0302txt 0064

template Header {
 <3D82AB43-62DA-11cf-AB39-0020AF71E433>
 WORD major; WORD minor; DWORD flags;
}
template Vector {
 <3D82AB5E-62DA-11cf-AB39-0020AF71E433>
 FLOAT x; FLOAT y; FLOAT z;
}
template Coords2d {
 <F6F23F44-7686-11cf-8F52-0040333594A3>
 FLOAT u; FLOAT v;
}
template ColorRGBA {
 <35FF44E0-6C7C-11cf-8F52-0040333594A3>
 FLOAT red; FLOAT green; FLOAT blue; FLOAT alpha;
}
template ColorRGB {
 <D3E16E81-7835-11cf-8F52-0040333594A3>
 FLOAT red; FLOAT green; FLOAT blue;
}
template TextureFilename {
 <A42790E1-7810-11cf-8F52-0040333594A3>
 STRING filename;
}
template Material {
 <3D82AB4D-62DA-11cf-AB39-0020AF71E433>
 ColorRGBA faceColor; FLOAT power; ColorRGB specularColor; ColorRGB emissiveColor; [TextureFilename]
}
template MeshFace {
 <3D82AB5F-62DA-11cf-AB39-0020AF71E433>
 DWORD nFaceVertexIndices; array DWORD faceVertexIndices[nFaceVertexIndices];
}
template MeshNormals {
 <F6F23F43-7686-11cf-8F52-0040333594A3>
 DWORD nNormals; array Vector normals[nNormals]; DWORD nFaceNormals; array MeshFace faceNormals[nFaceNormals];
}
template MeshTextureCoords {
 <F6F23F40-7686-11cf-8F52-0040333594A3>
 DWORD nTextureCoords; array Coords2d textureCoords[nTextureCoords];
}
template MeshMaterialList {
 <F6F23F42-7686-11cf-8F52-0040333594A3>
 DWORD nMaterials; DWORD nFaceIndexes; array DWORD faceIndexes[nFaceIndexes]; [Material]
}
template Mesh {
 <3D82AB44-62DA-11cf-AB39-0020AF71E433>
 DWORD nVertices; array Vector vertices[nVertices]; DWORD nFaces; array MeshFace faces[nFaces]; [MeshNormals] [MeshTextureCoords] [MeshMaterialList]
}
Header { 1; 0; 1; }
Mesh {
 8;
 -200;400;-2;, 200;400;-2;, 200;0;-2;, -200;0;-2;,
 200;400;2;, 200;0;2;, -200;400;2;, -200;0;2;;
 6;
 4;0,1,2,3;, 4;1,4,5,2;, 4;4,6,7,5;, 4;6,0,3,7;, 4;6,4,1,0;, 4;3,2,5,7;;
 MeshMaterialList {
  1; 6; 0,0,0,0,0,0;;
  Material {
   0.12;0.12;0.12;1;;
   5;
   0;0;0;;
   0;0;0;;
   TextureFilename { "data\\TEXTURE\\wall000.jpg"; }
  }
 }
 MeshNormals {
  6;
  0;0;-1;, 1;0;0;, 0;0;1;, -1;0;0;, 0;1;0;, 0;-1;0;;
  6;
  4;0,0,0,0;, 4;1,1,1,1;, 4;2,2,2,2;, 4;3,3,3,3;, 4;4,4,4,4;, 4;5,5,5,5;;
 }
 MeshTextureCoords {
  8;
  -1;-2.5;, 2;-2.5;, 2;0.5;, -1;0.5;, 2;-2.5;, 2;0.5;, -1;-2.5;, -1;0.5;;
 }
}
