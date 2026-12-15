#pragma once

#include "model/ModelExporterGltf.h"

#include "QtOpenGLViewer.h"

class ModelRenderWidget : public QtOpenGLViewer
{
    QOpenGLContext* m_openGLContext;
    unsigned int m_glVertexArray;
    unsigned int m_glVertexBufferObject;
    unsigned int m_glElementBufferObject;
    unsigned int m_shaderProgram;
    unsigned int m_uniformBufferObject;
    size_t m_indexCount;

public:
    ModelRenderWidget(QWidget *parent = NULL);

    void initializeGL() override;
    void drawScene() override;

    void loadModel(const WarframeExporter::Model::ModelBodyExternal& modelExternal, const WarframeExporter::Model::ModelBodyInternal& modelInternal, const WarframeExporter::Model::ModelHeaderInternal headerInternal);

private:
    void loadShaders();
    void loadModel();
    void loadUniforms();

    void updateUniform();
};
